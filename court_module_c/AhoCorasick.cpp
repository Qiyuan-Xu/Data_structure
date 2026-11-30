#include "AhoCorasick.h"
#include <queue>
#include <stdexcept>

AhoCorasick::AhoCorasick(const std::vector<std::string>& patterns)
    : nodes_(1), patternCount_(patterns.size()) {
    for (std::size_t id = 0; id < patterns.size(); ++id) {
        if (patterns[id].empty()) throw std::invalid_argument("AC 模式串不能为空。");
        std::size_t state = 0;
        for (unsigned char byte : patterns[id]) {
            auto it = nodes_[state].next.find(byte);
            if (it == nodes_[state].next.end()) {
                const std::size_t newState = nodes_.size();
                nodes_[state].next.emplace(byte, newState);
                nodes_.emplace_back();
                state = newState;
            } else {
                state = it->second;
            }
        }
        nodes_[state].outputs.push_back(id);
    }

    std::queue<std::size_t> pending;
    for (const auto& edge : nodes_[0].next) {
        nodes_[edge.second].failure = 0;
        pending.push(edge.second);
    }
    while (!pending.empty()) {
        const std::size_t state = pending.front();
        pending.pop();
        for (const auto& edge : nodes_[state].next) {
            const unsigned char byte = edge.first;
            const std::size_t child = edge.second;
            std::size_t fallback = nodes_[state].failure;
            while (fallback != 0 && nodes_[fallback].next.find(byte) == nodes_[fallback].next.end())
                fallback = nodes_[fallback].failure;
            auto it = nodes_[fallback].next.find(byte);
            if (it != nodes_[fallback].next.end() && it->second != child)
                nodes_[child].failure = it->second;
            else
                nodes_[child].failure = 0;
            const auto& inherited = nodes_[nodes_[child].failure].outputs;
            nodes_[child].outputs.insert(nodes_[child].outputs.end(), inherited.begin(), inherited.end());
            pending.push(child);
        }
    }
}

std::vector<bool> AhoCorasick::scanAll(const std::string& text,
                                      ACScanStats* stats) const {
    std::vector<bool> found(patternCount_, false);
    ACScanStats local;
    std::size_t state = 0;
    for (unsigned char byte : text) {
        ++local.bytesScanned;
        while (state != 0 && nodes_[state].next.find(byte) == nodes_[state].next.end()) {
            state = nodes_[state].failure;
            ++local.transitions;
        }
        auto it = nodes_[state].next.find(byte);
        if (it != nodes_[state].next.end()) state = it->second;
        ++local.transitions;
        for (std::size_t id : nodes_[state].outputs) {
            if (!found[id]) {
                found[id] = true;
                ++local.matchesReported;
            }
        }
    }
    if (stats) *stats = local;
    return found;
}

std::size_t AhoCorasick::patternCount() const { return patternCount_; }
