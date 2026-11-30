#include "CauseTrie.h"
#include <stdexcept>
#include <algorithm>

CauseTrie::CauseTrie() = default;

CauseTrie::CauseTrie(const std::vector<std::string>& causes) {
    for (const auto& cause : causes) insert(cause);
}

CauseTrie::Node* CauseTrie::findChild(Node& node, unsigned char byte) {
    for (auto& edge : node.children) if (edge.first == byte) return edge.second.get();
    return nullptr;
}

const CauseTrie::Node* CauseTrie::findChild(const Node& node, unsigned char byte) {
    for (const auto& edge : node.children) if (edge.first == byte) return edge.second.get();
    return nullptr;
}

void CauseTrie::insert(const std::string& cause) {
    if (cause.empty()) throw std::invalid_argument("Trie 不接受空案由。");
    Node* current = &root_;
    for (unsigned char byte : cause) {
        Node* next = findChild(*current, byte);
        if (!next) {
            current->children.emplace_back(byte, std::make_unique<Node>());
            next = current->children.back().second.get();
        }
        current = next;
    }
    if (!current->terminal) current->order = nextOrder_++;
    current->terminal = true;
    current->value = cause;
}

void CauseTrie::collect(const Node& node,
                        std::vector<std::pair<std::size_t, std::string>>& out) {
    if (node.terminal) out.emplace_back(node.order, node.value);
    for (const auto& edge : node.children) collect(*edge.second, out);
}

std::vector<std::string> CauseTrie::complete(const std::string& prefix,
                                             std::size_t limit) const {
    if (prefix.empty()) throw std::invalid_argument("案由前缀不能为空，请重新输入。");
    const Node* current = &root_;
    for (unsigned char byte : prefix) {
        current = findChild(*current, byte);
        if (!current) return {};
    }
    std::vector<std::pair<std::size_t, std::string>> ordered;
    collect(*current, ordered);
    std::sort(ordered.begin(), ordered.end(),
              [](const auto& left, const auto& right) { return left.first < right.first; });
    std::vector<std::string> result;
    for (const auto& item : ordered) {
        if (limit && result.size() >= limit) break;
        result.push_back(item.second);
    }
    return result;
}
