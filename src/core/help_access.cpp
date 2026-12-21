// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_access.hpp"

#include <algorithm>
#include <utility>

namespace polarpins::core {
namespace {

bool IsListItem(HelpBlockKind kind) {
    return kind == HelpBlockKind::Item || kind == HelpBlockKind::Feature ||
           kind == HelpBlockKind::Step || kind == HelpBlockKind::Option;
}

size_t Add(std::vector<HelpAccessNode>& nodes, size_t parent, HelpAccessNode node) {
    node.parent = parent;
    nodes.push_back(std::move(node));
    const size_t added = nodes.size() - 1;
    nodes[parent].children.push_back(added);
    return added;
}

HelpAccessNode NodeOf(const HelpBlock& block, size_t index) {
    HelpAccessNode node;
    node.block = index;
    node.name = block.text;
    node.anchor = block.anchor;
    switch (block.kind) {
        case HelpBlockKind::Title:
            node.kind = HelpAccessKind::Heading;
            node.level = 1;
            break;
        case HelpBlockKind::Heading:
            node.kind = HelpAccessKind::Heading;
            node.level = 2;
            break;
        case HelpBlockKind::Subheading:
            node.kind = HelpAccessKind::Heading;
            node.level = 3;
            break;
        case HelpBlockKind::Picture:
            node.kind = HelpAccessKind::Picture;
            node.name = block.description;
            break;
        default:
            node.kind = IsListItem(block.kind) ? HelpAccessKind::ListItem : HelpAccessKind::Text;
            break;
    }
    return node;
}

// The words of a link, as far as the text of its block goes.
std::wstring TextOf(const HelpBlock& block, HelpRange range) {
    if (range.start >= block.text.size()) {
        return {};
    }
    return block.text.substr(range.start, range.length);
}

}  // namespace

std::vector<HelpAccessNode> HelpAccessTree(const HelpPage& page) {
    std::vector<HelpAccessNode> nodes(1);
    nodes[0].kind = HelpAccessKind::Document;
    // The list that the items go into while they come one after another, and of which kind.
    std::optional<size_t> list;
    HelpBlockKind listed = HelpBlockKind::Item;
    for (size_t index = 0; index < page.blocks.size(); ++index) {
        const HelpBlock& block = page.blocks[index];
        if (block.kind == HelpBlockKind::Title && nodes[0].name.empty()) {
            nodes[0].name = block.text;
        }
        size_t parent = 0;
        if (IsListItem(block.kind)) {
            if (!list.has_value() || listed != block.kind) {
                HelpAccessNode of;
                of.kind = HelpAccessKind::List;
                list = Add(nodes, 0, std::move(of));
                listed = block.kind;
            }
            parent = *list;
        } else {
            list.reset();
        }
        const size_t node = Add(nodes, parent, NodeOf(block, index));
        if (parent != 0) {
            nodes[node].position = static_cast<int>(nodes[parent].children.size());
        }
        for (size_t link = 0; link < block.links.size(); ++link) {
            HelpAccessNode of;
            of.kind = HelpAccessKind::Link;
            of.block = index;
            of.link = link;
            of.name = TextOf(block, block.links[link].range);
            Add(nodes, node, std::move(of));
        }
        if (block.lastOfList) {
            list.reset();
        }
    }
    // Each item knows how many its list has, which is known when the list has ended.
    for (const HelpAccessNode& node : nodes) {
        if (node.kind == HelpAccessKind::List) {
            for (const size_t item : node.children) {
                nodes[item].count = static_cast<int>(node.children.size());
            }
        }
    }
    return nodes;
}

std::optional<size_t> FindHelpAccessNode(std::span<const HelpAccessNode> nodes, size_t block,
                                         std::optional<size_t> link) {
    const auto found = std::ranges::find_if(nodes, [block, link](const HelpAccessNode& node) {
        return node.block == block && node.link == link;
    });
    if (found == nodes.end()) {
        return std::nullopt;
    }
    return static_cast<size_t>(found - nodes.begin());
}

}  // namespace polarpins::core
