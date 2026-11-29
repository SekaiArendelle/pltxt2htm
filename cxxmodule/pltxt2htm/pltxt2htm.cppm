module;

#include <pltxt2htm/pltxt2htm.hh>

export module pltxt2htm;

export namespace pltxt2htm {

namespace container {

using ::pltxt2htm::container::Deque;
using ::pltxt2htm::container::BasicString;
using ::pltxt2htm::container::String;
using ::pltxt2htm::container::WString;
using ::pltxt2htm::container::U8String;
using ::pltxt2htm::container::U16String;
using ::pltxt2htm::container::U32String;
using ::pltxt2htm::container::Array;
using ::pltxt2htm::container::to_array;
using ::pltxt2htm::container::BasicStringView;
using ::pltxt2htm::container::StringView;
using ::pltxt2htm::container::WStringView;
using ::pltxt2htm::container::U8StringView;
using ::pltxt2htm::container::U16StringView;
using ::pltxt2htm::container::U32StringView;
using ::pltxt2htm::container::BasicCStringView;
using ::pltxt2htm::container::CStringView;
using ::pltxt2htm::container::WCStringView;
using ::pltxt2htm::container::U8CStringView;
using ::pltxt2htm::container::U16CStringView;
using ::pltxt2htm::container::U32CStringView;
using ::pltxt2htm::container::print_alias_define;
using ::pltxt2htm::container::scan_alias_define;
using ::pltxt2htm::container::scan_context_define;
using ::pltxt2htm::container::scan_context_eof_define;
using ::pltxt2htm::container::scan_context_type;
using ::pltxt2htm::container::Optional;
using ::pltxt2htm::container::NulloptType;
using ::pltxt2htm::container::nullopt;
using ::pltxt2htm::container::is_optional;
using ::pltxt2htm::container::NonZero;
using ::pltxt2htm::container::NonZeroU8;
using ::pltxt2htm::container::NonZeroU16;
using ::pltxt2htm::container::NonZeroU32;
using ::pltxt2htm::container::NonZeroU64;
using ::pltxt2htm::container::NonZeroUsize;
using ::pltxt2htm::container::Vector;
using ::pltxt2htm::container::InplaceVector;
using ::pltxt2htm::container::swap;

} // namespace container

// exported functions
using ::pltxt2htm::pltxt2common_html;
using ::pltxt2htm::pltxt2fixedadv_html;
using ::pltxt2htm::pltxt2plunity_introduction;
using ::pltxt2htm::parse_pltxt;
using ::pltxt2htm::inline_parse_pltxt;
using ::pltxt2htm::optimize_ast;

// exported constant global variables
namespace version {

using ::pltxt2htm::version::major;
using ::pltxt2htm::version::minor;
using ::pltxt2htm::version::patch;

} // namespace version

namespace numeric {

using ::pltxt2htm::numeric::UInt128;
using ::pltxt2htm::numeric::UInt192;
using ::pltxt2htm::numeric::bittest;
using ::pltxt2htm::numeric::bit_width;
using ::pltxt2htm::numeric::DivisionResult;
using ::pltxt2htm::numeric::divide;
using ::pltxt2htm::numeric::pow;

// Namespace-scope operator templates must also be reachable to importing translation units.
using ::pltxt2htm::numeric::operator+;
using ::pltxt2htm::numeric::operator-;
using ::pltxt2htm::numeric::operator/;
using ::pltxt2htm::numeric::operator%;
using ::pltxt2htm::numeric::operator&;
using ::pltxt2htm::numeric::operator|;
using ::pltxt2htm::numeric::operator^;
using ::pltxt2htm::numeric::operator==;
using ::pltxt2htm::numeric::operator<=>;
using ::pltxt2htm::numeric::operator<<;
using ::pltxt2htm::numeric::operator>>;
using ::pltxt2htm::numeric::operator+=;
using ::pltxt2htm::numeric::operator-=;
using ::pltxt2htm::numeric::operator*=;
using ::pltxt2htm::numeric::operator/=;
using ::pltxt2htm::numeric::operator%=;
using ::pltxt2htm::numeric::operator&=;
using ::pltxt2htm::numeric::operator|=;
using ::pltxt2htm::numeric::operator^=;
using ::pltxt2htm::numeric::operator<<=;
using ::pltxt2htm::numeric::operator>>=;
using ::pltxt2htm::numeric::operator++;
using ::pltxt2htm::numeric::operator--;

} // namespace numeric

// exported nodes
using ::pltxt2htm::NodeKind;

// table cell / text alignment
using ::pltxt2htm::TableAlign;
using ::pltxt2htm::TextAlign;

// size tag / font-size unit
using ::pltxt2htm::Unit;
using ::pltxt2htm::ValueWithUnit;

// vertical-align keywords and value
using ::pltxt2htm::VerticalAlignKeyword;
using ::pltxt2htm::VerticalAlignKind;
using ::pltxt2htm::VerticalAlignValue;

// ast2 types
using ::pltxt2htm::PlTxtNode;
using ::pltxt2htm::Ast;

// basic
using ::pltxt2htm::Text;
using ::pltxt2htm::InvalidUtf8;
using ::pltxt2htm::Group;
using ::pltxt2htm::CodeFence;
using ::pltxt2htm::Url;
using ::pltxt2htm::PlainText;

using ::pltxt2htm::LineBreak;
using ::pltxt2htm::Space;
using ::pltxt2htm::LessThan;
using ::pltxt2htm::GreaterThan;
using ::pltxt2htm::Tab;
using ::pltxt2htm::Ampersand;
using ::pltxt2htm::SingleQuote;
using ::pltxt2htm::DoubleQuote;

// html_node
using ::pltxt2htm::HtmlBr;

using ::pltxt2htm::HtmlH1;
using ::pltxt2htm::HtmlH2;
using ::pltxt2htm::HtmlH3;
using ::pltxt2htm::HtmlH4;
using ::pltxt2htm::HtmlH5;
using ::pltxt2htm::HtmlH6;

using ::pltxt2htm::HtmlP;
using ::pltxt2htm::HtmlDel;
using ::pltxt2htm::HtmlU;
using ::pltxt2htm::HtmlS;
using ::pltxt2htm::HtmlSup;
using ::pltxt2htm::HtmlSub;
using ::pltxt2htm::HtmlHr;
using ::pltxt2htm::HtmlNote;

using ::pltxt2htm::HtmlEm;
using ::pltxt2htm::HtmlStrong;
using ::pltxt2htm::HtmlMark;

using ::pltxt2htm::ListUl;
using ::pltxt2htm::ListOl;
using ::pltxt2htm::ListLi;
using ::pltxt2htm::ListLiCheckbox;

using ::pltxt2htm::HtmlCode;
using ::pltxt2htm::HtmlBlockquote;

// table nodes (shared by HTML <table> and Markdown pipe tables)
using ::pltxt2htm::Table;
using ::pltxt2htm::TableTr;
using ::pltxt2htm::TableTd;
using ::pltxt2htm::TableTh;
using ::pltxt2htm::TableThead;
using ::pltxt2htm::TableTbody;
using ::pltxt2htm::TableTfoot;
using ::pltxt2htm::TableCaption;
using ::pltxt2htm::TableColgroup;
using ::pltxt2htm::TableCol;

using ::pltxt2htm::HtmlSpan;
using ::pltxt2htm::HtmlDiv;
using ::pltxt2htm::HtmlA;
using ::pltxt2htm::HtmlImg;

// markdown_node
using ::pltxt2htm::MdAtxH1;
using ::pltxt2htm::MdAtxH2;
using ::pltxt2htm::MdAtxH3;
using ::pltxt2htm::MdAtxH4;
using ::pltxt2htm::MdAtxH5;
using ::pltxt2htm::MdAtxH6;
using ::pltxt2htm::MdEscape;
using ::pltxt2htm::MdHr;
using ::pltxt2htm::MdCodeSpan1Backtick;
using ::pltxt2htm::MdCodeSpan2Backtick;
using ::pltxt2htm::MdCodeSpan3Backtick;
using ::pltxt2htm::MdSingleEmphasisAsterisk;
using ::pltxt2htm::MdDoubleEmphasisAsterisk;
using ::pltxt2htm::MdTripleEmphasisAsterisk;
using ::pltxt2htm::MdSingleEmphasisUnderscore;
using ::pltxt2htm::MdDoubleEmphasisUnderscore;
using ::pltxt2htm::MdTripleEmphasisUnderscore;
using ::pltxt2htm::MdDel;
using ::pltxt2htm::MdLink;
using ::pltxt2htm::MdImage;
using ::pltxt2htm::MdBlockQuotes;

using ::pltxt2htm::MdLatexInline;
using ::pltxt2htm::MdLatexBlock;

// physics_lab_node
using ::pltxt2htm::PlA;
using ::pltxt2htm::PlObjectId;
using ::pltxt2htm::PlExperiment;
using ::pltxt2htm::PlExperiments;
using ::pltxt2htm::PlDiscussion;
using ::pltxt2htm::PlDiscussions;
using ::pltxt2htm::PlUser;
using ::pltxt2htm::PlTrigger;
using ::pltxt2htm::PlInternal;
using ::pltxt2htm::PlExternal;
using ::pltxt2htm::PlMacroProject;
using ::pltxt2htm::PlMacroVisitor;
using ::pltxt2htm::PlMacroAuthor;
using ::pltxt2htm::PlMacroCoauthors;

// unity_node
using ::pltxt2htm::FontSize;
using ::pltxt2htm::UnityColor;
using ::pltxt2htm::UnitySize;
using ::pltxt2htm::UnityVoffset;
using ::pltxt2htm::UnityAlign;
using ::pltxt2htm::UnityMark;
using ::pltxt2htm::UnityMargin;
using ::pltxt2htm::UnityLink;
using ::pltxt2htm::UnityB;
using ::pltxt2htm::UnityI;

} // namespace pltxt2htm
