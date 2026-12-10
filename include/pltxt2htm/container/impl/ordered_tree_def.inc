/**
 * @file ordered_tree_def.inc
 * @brief Contract-checked definitions for the shared ordered AVL tree.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container::details {

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
template<bool is_const>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::BasicIterator<is_const>::operator*(
    this BasicIterator const& self) noexcept -> reference {
    pltxt2htm_assert(self.node != nullptr && !self.node->is_header, u8"Dereferencing an invalid ordered-tree iterator");
    return static_cast<node_pointer>(self.node)->value;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
template<bool is_const>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::BasicIterator<is_const>::operator++(
    this BasicIterator& self) noexcept -> BasicIterator& {
    pltxt2htm_assert(self.node != nullptr && !self.node->is_header, u8"Incrementing an invalid ordered-tree iterator");
    if (self.node->right != nullptr) {
        self.node = self.node->right;
        while (self.node->left != nullptr) {
            self.node = self.node->left;
        }
        return self;
    }
    base_pointer child{self.node};
    base_pointer parent{child->parent};
    while (!parent->is_header && child == parent->right) {
        child = parent;
        parent = parent->parent;
    }
    self.node = parent;
    return self;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
template<bool is_const>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::BasicIterator<is_const>::operator--(
    this BasicIterator& self) noexcept -> BasicIterator& {
    pltxt2htm_assert(self.node != nullptr, u8"Decrementing an invalid ordered-tree iterator");
    if (self.node->is_header) {
        pltxt2htm_assert(self.node->right != self.node, u8"Decrementing the end of an empty ordered tree");
        self.node = self.node->right;
        return self;
    }
    if (self.node->left != nullptr) {
        self.node = self.node->left;
        while (self.node->right != nullptr) {
            self.node = self.node->right;
        }
        return self;
    }
    base_pointer child{self.node};
    base_pointer parent{child->parent};
    while (!parent->is_header && child == parent->left) {
        child = parent;
        parent = parent->parent;
    }
    pltxt2htm_assert(!parent->is_header, u8"Decrementing the beginning of an ordered tree");
    self.node = parent;
    return self;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::operator=(this OrderedTree& self,
                                                                             OrderedTree const& other) noexcept
    -> OrderedTree&
    requires (::std::is_nothrow_copy_constructible_v<value_type> &&
              ::std::is_nothrow_copy_constructible_v<key_compare> && ordered_tree_nothrow_swappable<key_compare>)
{
#if defined(PLTXT2HTM_INTERNAL_USE)
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other), u8"Internal self-assignment is not allowed");
#else
    if (::std::addressof(self) == ::std::addressof(other)) [[unlikely]] {
        return self;
    }
#endif
    OrderedTree copy{other};
    self.swap(copy);
    return self;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::operator=(this OrderedTree& self,
                                                                             OrderedTree&& other) noexcept
    -> OrderedTree&
    requires ordered_tree_nothrow_swappable<key_compare>
{
#if defined(PLTXT2HTM_INTERNAL_USE)
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other), u8"Internal self-assignment is not allowed");
#else
    if (::std::addressof(self) == ::std::addressof(other)) [[unlikely]] {
        return self;
    }
#endif
    self.swap(other);
    return self;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
constexpr void OrderedTree<Value, KeyOfValue, Compare, Allocator>::link_node(this OrderedTree& self, Node* node,
                                                                             InsertionPosition position) noexcept {
    // Duplicates are rejected before this point, so a full tree can still be
    // queried with emplace without reporting a capacity violation.
    pltxt2htm_assert(self.element_count < self.max_size(), u8"Ordered tree size exceeds max_size");
    node->parent = position.parent;
    if (position.parent->is_header) {
        self.header.parent = node;
        self.header.left = node;
        self.header.right = node;
    }
    else if (position.insert_left) {
        position.parent->left = node;
        if (self.header.left == position.parent) {
            self.header.left = node;
        }
    }
    else {
        position.parent->right = node;
        if (self.header.right == position.parent) {
            self.header.right = node;
        }
    }
    ++self.element_count;
    self.rebalance(position.parent);
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::erase(this OrderedTree& self,
                                                                         const_iterator position) noexcept -> iterator {
    pltxt2htm_assert(self.owns_node(position.node) && !position.node->is_header,
                     u8"Erasing an invalid or foreign ordered-tree iterator");
    NodeBase* const erased{const_cast<NodeBase*>(position.node)};
    iterator next{erased};
    ++next;

    NodeBase* rebalance_from{};
    if (erased->left == nullptr) {
        rebalance_from = erased->parent;
        self.replace_link(erased, erased->right);
    }
    else if (erased->right == nullptr) {
        rebalance_from = erased->parent;
        self.replace_link(erased, erased->left);
    }
    else {
        NodeBase* const successor{minimum(erased->right)};
        if (successor->parent == erased) {
            rebalance_from = successor;
        }
        else {
            // Detach the successor from its old subtree. Its former parent is
            // the first potentially shorter ancestor; its new ancestry will
            // lead through the successor again after the transplant.
            rebalance_from = successor->parent;
            self.replace_link(successor, successor->right);
            successor->right = erased->right;
            successor->right->parent = successor;
        }
        self.replace_link(erased, successor);
        successor->left = erased->left;
        successor->left->parent = successor;
        successor->height = erased->height;
    }

    --self.element_count;
    destroy_node(static_cast<Node*>(erased));
    self.rebalance(rebalance_from);
    self.refresh_extrema();
    return next;
}

template<typename Value, typename KeyOfValue, typename Compare, typename Allocator>
constexpr auto OrderedTree<Value, KeyOfValue, Compare, Allocator>::erase(this OrderedTree& self, const_iterator first,
                                                                         const_iterator last) noexcept -> iterator {
    pltxt2htm_assert(self.owns_node(first.node) && self.owns_node(last.node),
                     u8"Erasing an invalid or foreign ordered-tree range");
    // Validate reachability before mutation so reversed ranges fail without
    // first erasing the suffix. No ordering comparisons or value copies occur.
    const_iterator current{first};
    while (current != last) {
        pltxt2htm_assert(current != self.cend(), u8"Ordered-tree erasure range is not reachable");
        ++current;
    }
    while (first != last) {
        first = self.erase(first);
    }
    return iterator{const_cast<NodeBase*>(last.node)};
}

} // namespace pltxt2htm::container::details

#include "../../details/macros/pop_contracts.hh"
