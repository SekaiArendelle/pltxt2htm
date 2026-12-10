/**
 * @file ordered_tree_decl.hh
 * @brief Shared AVL storage for the ordered associative containers.
 * @details Contract-checked members are defined in ordered_tree_def.inc, which
 *          the container wrappers include after this declaration header.
 */

#pragma once

#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

#include <fast_io/fast_io_core.h>

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container::details {

/** @brief Both boolean comparisons, including conversion of their results, cannot throw. */
template<typename Compare, typename L, typename R>
concept ordered_tree_comparable = requires(Compare const& compare, L const& left, R const& right) {
    { static_cast<bool>(compare(left, right)) } noexcept -> ::std::same_as<bool>;
    { static_cast<bool>(compare(right, left)) } noexcept -> ::std::same_as<bool>;
};

template<typename T>
concept ordered_tree_nothrow_swappable = requires(T& left, T& right) {
    { ::std::swap(left, right) } noexcept;
};

template<typename Value, typename... Args>
struct OrderedTreeNothrowConstruction : ::std::bool_constant<::std::is_nothrow_constructible_v<Value, Args...>> {};

template<typename Value, typename Tuple>
struct OrderedTreeNothrowTupleConstruction : ::std::false_type {};

template<typename Value, typename... Args>
struct OrderedTreeNothrowTupleConstruction<Value, ::std::tuple<Args...>>
    : OrderedTreeNothrowConstruction<Value, Args...> {};

// Standard libraries need not declare pair's piecewise constructor noexcept.
// Check the tuple transfers and the actual element constructions instead.
template<typename First, typename Second, typename Tag, typename FirstTuple, typename SecondTuple>
    requires ::std::same_as<::std::remove_cvref_t<Tag>, ::std::piecewise_construct_t>
struct OrderedTreeNothrowConstruction<::std::pair<First, Second>, Tag, FirstTuple, SecondTuple>
    : ::std::conjunction<::std::is_nothrow_constructible<::std::piecewise_construct_t, Tag>,
                         ::std::is_nothrow_constructible<::std::remove_cvref_t<FirstTuple>, FirstTuple>,
                         ::std::is_nothrow_constructible<::std::remove_cvref_t<SecondTuple>, SecondTuple>,
                         OrderedTreeNothrowTupleConstruction<First, ::std::remove_cvref_t<FirstTuple>>,
                         OrderedTreeNothrowTupleConstruction<Second, ::std::remove_cvref_t<SecondTuple>>> {};

template<typename Value, typename... Args>
concept ordered_tree_nothrow_constructible = OrderedTreeNothrowConstruction<Value, Args...>::value;

/**
 * @brief A node-based unique-key AVL tree with a value-less embedded header.
 * @details Element iterators and references survive insertion, rotations, and
 *          erasure of other elements. They follow their nodes across swap and
 *          move, including traversal to the destination's end. Past-the-end
 *          iterators belong to the embedded header and do not follow nodes.
 *          KeyOfValue::get must return the immutable ordering key. Comparisons
 *          must establish a strict weak order and complete without throwing.
 */
template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
class OrderedTree {
public:
    using value_type = Value;
    using key_type = typename KeyOfValue::key_type;
    using key_compare = Compare;
    using allocator_type = Allocator;
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = value_type const&;
    using pointer = value_type*;
    using const_pointer = value_type const*;

private:
    struct NodeBase {
        NodeBase* parent{};
        NodeBase* left{};
        NodeBase* right{};
        int height{1};
        bool is_header{};
    };

    struct Node : NodeBase {
        value_type value;

        template<typename... Args>
        constexpr explicit Node(Args&&... args) noexcept
            requires ordered_tree_nothrow_constructible<value_type, Args...>
            : value(::std::forward<Args>(args)...) {
        }
    };

    using node_allocator = ::fast_io::typed_generic_allocator_adapter<allocator_type, Node>;

    static_assert(!node_allocator::has_status, "OrderedTree requires a stateless fast_io allocator");
    static_assert(::std::is_nothrow_default_constructible_v<allocator_type>,
                  "OrderedTree requires a nothrow-default-constructible allocator");
    static_assert(::std::is_nothrow_destructible_v<value_type>, "OrderedTree requires nothrow-destructible elements");
    static_assert(::std::is_nothrow_destructible_v<key_compare>,
                  "OrderedTree requires a nothrow-destructible comparator");
    static_assert(requires(value_type const& value) {
        { KeyOfValue::get(value) } noexcept -> ::std::same_as<key_type const&>;
    });

#if __has_cpp_attribute(msvc::no_unique_address)
    [[msvc::no_unique_address]]
#else
    [[no_unique_address]]
#endif
    key_compare comparator{};
    NodeBase header{nullptr, ::std::addressof(header), ::std::addressof(header), 0, true};
    size_type element_count{};

    [[nodiscard]]
    static constexpr auto minimum(NodeBase* node) noexcept -> NodeBase* {
        while (node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    [[nodiscard]]
    static constexpr auto maximum(NodeBase* node) noexcept -> NodeBase* {
        while (node->right != nullptr) {
            node = node->right;
        }
        return node;
    }

    [[nodiscard]]
    static constexpr auto node_height(NodeBase const* node) noexcept -> int {
        return node == nullptr ? 0 : node->height;
    }

    static constexpr void update_height(NodeBase* node) noexcept {
        int const left{node_height(node->left)};
        int const right{node_height(node->right)};
        node->height = (left < right ? right : left) + 1;
    }

    [[nodiscard]]
    static constexpr auto balance(NodeBase const* node) noexcept -> int {
        return node_height(node->left) - node_height(node->right);
    }

    [[nodiscard]]
    constexpr auto owns_node(this OrderedTree const& self, NodeBase const* node) noexcept -> bool {
        while (node != nullptr && !node->is_header) {
            node = node->parent;
        }
        return node == ::std::addressof(self.header);
    }

    constexpr void reset_empty(this OrderedTree& self) noexcept {
        self.header.parent = nullptr;
        self.header.left = ::std::addressof(self.header);
        self.header.right = ::std::addressof(self.header);
        self.element_count = 0;
    }

    constexpr void repair_header(this OrderedTree& self) noexcept {
        if (self.header.parent != nullptr) {
            self.header.parent->parent = ::std::addressof(self.header);
        }
        else {
            self.header.left = ::std::addressof(self.header);
            self.header.right = ::std::addressof(self.header);
        }
    }

    constexpr void refresh_extrema(this OrderedTree& self) noexcept {
        if (self.header.parent == nullptr) {
            self.header.left = ::std::addressof(self.header);
            self.header.right = ::std::addressof(self.header);
            return;
        }
        self.header.left = minimum(self.header.parent);
        self.header.right = maximum(self.header.parent);
    }

    constexpr void take_nodes(this OrderedTree& self, OrderedTree& other) noexcept {
        self.header.parent = other.header.parent;
        self.header.left = other.header.left;
        self.header.right = other.header.right;
        self.element_count = other.element_count;
        self.repair_header();
        other.reset_empty();
    }

    template<typename... Args>
    [[nodiscard]]
    static constexpr auto create_node(Args&&... args) noexcept -> Node*
        requires ordered_tree_nothrow_constructible<value_type, Args...>
    {
        return ::std::construct_at(node_allocator::allocate(1), ::std::forward<Args>(args)...);
    }

    static constexpr void destroy_node(Node* node) noexcept {
        ::std::destroy_at(node);
        node_allocator::deallocate_n(node, 1);
    }

    static constexpr void destroy_subtree(NodeBase* node) noexcept {
        if (node == nullptr) {
            return;
        }
        destroy_subtree(node->left);
        destroy_subtree(node->right);
        destroy_node(static_cast<Node*>(node));
    }

    [[nodiscard]]
    static constexpr auto clone_subtree(NodeBase const* source, NodeBase* parent) noexcept -> NodeBase*
        requires ::std::is_nothrow_copy_constructible_v<value_type>
    {
        if (source == nullptr) {
            return nullptr;
        }
        Node* const copy{create_node(static_cast<Node const*>(source)->value)};
        copy->parent = parent;
        copy->height = source->height;
        copy->left = clone_subtree(source->left, copy);
        copy->right = clone_subtree(source->right, copy);
        return copy;
    }

    constexpr void replace_link(this OrderedTree& self, NodeBase* old_node, NodeBase* replacement) noexcept {
        NodeBase* const parent{old_node->parent};
        if (parent->is_header) {
            self.header.parent = replacement;
        }
        else if (parent->left == old_node) {
            parent->left = replacement;
        }
        else {
            parent->right = replacement;
        }
        if (replacement != nullptr) {
            replacement->parent = parent;
        }
    }

    // A rotation changes only links and heights; it never touches a stored value.
    constexpr auto rotate_left(this OrderedTree& self, NodeBase* node) noexcept -> NodeBase* {
        NodeBase* const promoted{node->right};
        node->right = promoted->left;
        if (node->right != nullptr) {
            node->right->parent = node;
        }
        self.replace_link(node, promoted);
        promoted->left = node;
        node->parent = promoted;
        update_height(node);
        update_height(promoted);
        return promoted;
    }

    constexpr auto rotate_right(this OrderedTree& self, NodeBase* node) noexcept -> NodeBase* {
        NodeBase* const promoted{node->left};
        node->left = promoted->right;
        if (node->left != nullptr) {
            node->left->parent = node;
        }
        self.replace_link(node, promoted);
        promoted->right = node;
        node->parent = promoted;
        update_height(node);
        update_height(promoted);
        return promoted;
    }

    constexpr void rebalance(this OrderedTree& self, NodeBase* node) noexcept {
        while (!node->is_header) {
            update_height(node);
            int const node_balance{balance(node)};
            if (node_balance > 1) {
                if (balance(node->left) < 0) {
                    self.rotate_left(node->left);
                }
                node = self.rotate_right(node);
            }
            else if (node_balance < -1) {
                if (balance(node->right) > 0) {
                    self.rotate_right(node->right);
                }
                node = self.rotate_left(node);
            }
            node = node->parent;
        }
    }

    struct InsertionPosition {
        NodeBase* parent;
        NodeBase* existing;
        bool insert_left;
    };

    template<typename K>
    [[nodiscard]]
    constexpr auto insertion_position(this OrderedTree& self, K const& key) noexcept -> InsertionPosition
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        key_compare const& compare{self.comparator};
        NodeBase* parent{::std::addressof(self.header)};
        NodeBase* current{self.header.parent};
        bool insert_left{};
        while (current != nullptr) {
            parent = current;
            key_type const& current_key{KeyOfValue::get(static_cast<Node const*>(current)->value)};
            if (static_cast<bool>(compare(key, current_key))) {
                insert_left = true;
                current = current->left;
            }
            else if (static_cast<bool>(compare(current_key, key))) {
                insert_left = false;
                current = current->right;
            }
            else {
                return {parent, current, false};
            }
        }
        return {parent, nullptr, insert_left};
    }

    constexpr void link_node(this OrderedTree& self, Node* node, InsertionPosition position) noexcept;

    template<typename K>
    [[nodiscard]]
    constexpr auto find_node(this OrderedTree const& self, K const& key) noexcept -> NodeBase const*
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        NodeBase const* current{self.header.parent};
        while (current != nullptr) {
            key_type const& current_key{KeyOfValue::get(static_cast<Node const*>(current)->value)};
            if (static_cast<bool>(self.comparator(key, current_key))) {
                current = current->left;
            }
            else if (static_cast<bool>(self.comparator(current_key, key))) {
                current = current->right;
            }
            else {
                return current;
            }
        }
        return ::std::addressof(self.header);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto lower_bound_node(this OrderedTree const& self, K const& key) noexcept -> NodeBase const*
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        NodeBase const* result{::std::addressof(self.header)};
        NodeBase const* current{self.header.parent};
        while (current != nullptr) {
            if (static_cast<bool>(self.comparator(KeyOfValue::get(static_cast<Node const*>(current)->value), key))) {
                current = current->right;
            }
            else {
                result = current;
                current = current->left;
            }
        }
        return result;
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto upper_bound_node(this OrderedTree const& self, K const& key) noexcept -> NodeBase const*
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        NodeBase const* result{::std::addressof(self.header)};
        NodeBase const* current{self.header.parent};
        while (current != nullptr) {
            if (static_cast<bool>(self.comparator(key, KeyOfValue::get(static_cast<Node const*>(current)->value)))) {
                result = current;
                current = current->left;
            }
            else {
                current = current->right;
            }
        }
        return result;
    }

public:
    template<bool is_const>
    class BasicIterator {
        using base_pointer = ::std::conditional_t<is_const, NodeBase const*, NodeBase*>;
        using node_pointer = ::std::conditional_t<is_const, Node const*, Node*>;
        base_pointer node{};

        constexpr explicit BasicIterator(base_pointer node_) noexcept
            : node{node_} {
        }

        friend class OrderedTree;
        template<bool>
        friend class BasicIterator;

    public:
        using iterator_category = ::std::bidirectional_iterator_tag;
        using iterator_concept = ::std::bidirectional_iterator_tag;
        using value_type = Value;
        using difference_type = ::std::ptrdiff_t;
        using reference = ::std::conditional_t<is_const, Value const&, Value&>;
        using pointer = ::std::conditional_t<is_const, Value const*, Value*>;

        constexpr BasicIterator() noexcept = default;

        template<bool other_const>
        constexpr BasicIterator(BasicIterator<other_const> const& other) noexcept
            requires (is_const && !other_const)
            : node{other.node} {
        }

        [[nodiscard]]
        constexpr auto operator*(this BasicIterator const& self) noexcept -> reference;

        [[nodiscard]]
        constexpr auto operator->(this BasicIterator const& self) noexcept -> pointer {
            return ::std::addressof(*self);
        }

        constexpr auto operator++(this BasicIterator& self) noexcept -> BasicIterator&;

        constexpr auto operator++(this BasicIterator& self, int) noexcept -> BasicIterator {
            BasicIterator old{self};
            ++self;
            return old;
        }

        constexpr auto operator--(this BasicIterator& self) noexcept -> BasicIterator&;

        constexpr auto operator--(this BasicIterator& self, int) noexcept -> BasicIterator {
            BasicIterator old{self};
            --self;
            return old;
        }

        template<bool other_const>
        [[nodiscard]]
        constexpr auto operator==(this BasicIterator const& self, BasicIterator<other_const> other) noexcept -> bool {
            return self.node == other.node;
        }
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;
    using reverse_iterator = ::std::reverse_iterator<iterator>;
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;

    constexpr OrderedTree() noexcept
        requires ::std::is_nothrow_default_constructible_v<key_compare>
    = default;

    constexpr explicit OrderedTree(key_compare const& compare) noexcept
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
        : comparator(compare) {
    }

    constexpr OrderedTree(OrderedTree const& other) noexcept
        requires (::std::is_nothrow_copy_constructible_v<value_type> &&
                  ::std::is_nothrow_copy_constructible_v<key_compare>)
        : comparator(other.comparator) {
        header.parent = clone_subtree(other.header.parent, ::std::addressof(header));
        element_count = other.element_count;
        this->refresh_extrema();
    }

    constexpr OrderedTree(OrderedTree&& other) noexcept
        requires ::std::is_nothrow_move_constructible_v<key_compare>
        : comparator(::std::move(other.comparator)) {
        this->take_nodes(other);
    }

    constexpr ~OrderedTree() noexcept {
        this->clear();
    }

    /// @pre Internal callers must not assign the tree to itself.
    constexpr auto operator=(this OrderedTree& self, OrderedTree const& other) noexcept -> OrderedTree&
        requires (::std::is_nothrow_copy_constructible_v<value_type> &&
                  ::std::is_nothrow_copy_constructible_v<key_compare> && ordered_tree_nothrow_swappable<key_compare>);

    /// @pre Internal callers must not assign the tree to itself.
    constexpr auto operator=(this OrderedTree& self, OrderedTree&& other) noexcept -> OrderedTree&
        requires ordered_tree_nothrow_swappable<key_compare>;

    [[nodiscard]]
    constexpr auto begin(this OrderedTree& self) noexcept -> iterator {
        return iterator{self.header.left};
    }

    [[nodiscard]]
    constexpr auto begin(this OrderedTree const& self) noexcept -> const_iterator {
        return const_iterator{self.header.left};
    }

    [[nodiscard]]
    constexpr auto cbegin(this OrderedTree const& self) noexcept -> const_iterator {
        return self.begin();
    }

    [[nodiscard]]
    constexpr auto end(this OrderedTree& self) noexcept -> iterator {
        return iterator{::std::addressof(self.header)};
    }

    [[nodiscard]]
    constexpr auto end(this OrderedTree const& self) noexcept -> const_iterator {
        return const_iterator{::std::addressof(self.header)};
    }

    [[nodiscard]]
    constexpr auto cend(this OrderedTree const& self) noexcept -> const_iterator {
        return self.end();
    }

    [[nodiscard]]
    constexpr auto rbegin(this OrderedTree& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto rbegin(this OrderedTree const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this OrderedTree const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto rend(this OrderedTree& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto rend(this OrderedTree const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crend(this OrderedTree const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto is_empty(this OrderedTree const& self) noexcept -> bool {
        return self.element_count == 0;
    }

    [[nodiscard]]
    constexpr auto size(this OrderedTree const& self) noexcept -> size_type {
        return self.element_count;
    }

    [[nodiscard]]
    static constexpr auto max_size() noexcept -> size_type {
        constexpr size_type allocation_limit{::std::numeric_limits<size_type>::max() / sizeof(Node)};
        constexpr size_type iterator_limit{static_cast<size_type>(::std::numeric_limits<difference_type>::max())};
        return allocation_limit < iterator_limit ? allocation_limit : iterator_limit;
    }

    [[nodiscard]]
    constexpr auto key_comp(this OrderedTree const& self) noexcept -> key_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        // Parentheses preserve copying even if Compare has a list constructor.
        return key_compare(self.comparator);
    }

    constexpr void clear(this OrderedTree& self) noexcept {
        destroy_subtree(self.header.parent);
        self.reset_empty();
    }

    constexpr void swap(this OrderedTree& self, OrderedTree& other) noexcept
        requires ordered_tree_nothrow_swappable<key_compare>
    {
        if (::std::addressof(self) == ::std::addressof(other)) {
            return;
        }
        ::std::swap(self.comparator, other.comparator);
        ::std::swap(self.header.parent, other.header.parent);
        ::std::swap(self.header.left, other.header.left);
        ::std::swap(self.header.right, other.header.right);
        ::std::swap(self.element_count, other.element_count);
        self.repair_header();
        other.repair_header();
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto find(this OrderedTree& self, K const& key) noexcept -> iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return iterator{const_cast<NodeBase*>(self.find_node(key))};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto find(this OrderedTree const& self, K const& key) noexcept -> const_iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return const_iterator{self.find_node(key)};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto lower_bound(this OrderedTree& self, K const& key) noexcept -> iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return iterator{const_cast<NodeBase*>(self.lower_bound_node(key))};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto lower_bound(this OrderedTree const& self, K const& key) noexcept -> const_iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return const_iterator{self.lower_bound_node(key)};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto upper_bound(this OrderedTree& self, K const& key) noexcept -> iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return iterator{const_cast<NodeBase*>(self.upper_bound_node(key))};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto upper_bound(this OrderedTree const& self, K const& key) noexcept -> const_iterator
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return const_iterator{self.upper_bound_node(key)};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto equal_range(this OrderedTree& self, K const& key) noexcept -> ::std::pair<iterator, iterator>
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return {self.lower_bound(key), self.upper_bound(key)};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto equal_range(this OrderedTree const& self, K const& key) noexcept
        -> ::std::pair<const_iterator, const_iterator>
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return {self.lower_bound(key), self.upper_bound(key)};
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto contains(this OrderedTree const& self, K const& key) noexcept -> bool
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return self.find(key) != self.end();
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto count(this OrderedTree const& self, K const& key) noexcept -> size_type
        requires ordered_tree_comparable<key_compare, key_type, K>
    {
        return self.contains(key) ? 1u : 0u;
    }

    template<typename... Args>
    constexpr auto emplace(this OrderedTree& self, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires (ordered_tree_nothrow_constructible<value_type, Args...> &&
                  ordered_tree_comparable<key_compare, key_type, key_type>)
    {
        Node* const node{create_node(::std::forward<Args>(args)...)};
        InsertionPosition const position{self.insertion_position(KeyOfValue::get(node->value))};
        if (position.existing != nullptr) {
            destroy_node(node);
            return {iterator{position.existing}, false};
        }
        self.link_node(node, position);
        return {iterator{node}, true};
    }

    /// @pre key must compare equivalent to the key of the value constructed from args.
    template<typename K, typename... Args>
    constexpr auto emplace_unique_key(this OrderedTree& self, K const& key, Args&&... args) noexcept
        -> ::std::pair<iterator, bool>
        requires (ordered_tree_comparable<key_compare, key_type, K> &&
                  ordered_tree_nothrow_constructible<value_type, Args...>)
    {
        InsertionPosition const position{self.insertion_position(key)};
        if (position.existing != nullptr) {
            return {iterator{position.existing}, false};
        }
        Node* const node{create_node(::std::forward<Args>(args)...)};
        self.link_node(node, position);
        return {iterator{node}, true};
    }

    constexpr auto erase(this OrderedTree& self, const_iterator position) noexcept -> iterator;

    constexpr auto erase(this OrderedTree& self, const_iterator first, const_iterator last) noexcept -> iterator;
};

} // namespace pltxt2htm::container::details

#include "../../details/macros/pop_macro_hygiene.hh"
