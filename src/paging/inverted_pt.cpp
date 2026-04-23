/**
 * @file inverted_pt.cpp
 * @brief Implementation of the InvertedPageTable class.
 *
 * Hash function: (PID ^ VPN) % bucket_count
 * Collision resolution: linked-list chaining with head insertion.
 */

#include "paging/inverted_pt.h"

namespace paging {

InvertedPageTable::InvertedPageTable(int bucket_count)
    : bucket_count_(bucket_count)
    , buckets_(bucket_count, nullptr)
{
}

InvertedPageTable::~InvertedPageTable() {
    // Walk every chain and free every node
    for (int i = 0; i < bucket_count_; ++i) {
        Node* current = buckets_[i];
        while (current != nullptr) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        buckets_[i] = nullptr;
    }
}

int InvertedPageTable::hash(proc_id_t pid, vpn_t vpn) const {
    // Simple XOR hash, same as original
    u64 combined = pid ^ vpn;
    return static_cast<int>(combined % bucket_count_);
}

InvertedPageTable::Node* InvertedPageTable::find_in_chain(
        Node* head, proc_id_t pid, vpn_t vpn) const {
    Node* current = head;
    while (current != nullptr) {
        if (current->pid == pid && current->vpn == vpn) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

std::optional<pfn_t> InvertedPageTable::lookup(proc_id_t pid, vpn_t vpn) const {
    int idx = hash(pid, vpn);
    Node* node = find_in_chain(buckets_[idx], pid, vpn);
    if (node != nullptr) {
        return node->pfn;
    }
    return std::nullopt;
}

void InvertedPageTable::insert(proc_id_t pid, vpn_t vpn, pfn_t pfn) {
    int idx = hash(pid, vpn);

    // Check if mapping already exists (update in place)
    Node* existing = find_in_chain(buckets_[idx], pid, vpn);
    if (existing != nullptr) {
        existing->pfn = pfn;
        return;
    }

    // Insert new node at the head of the chain
    Node* new_node = new Node{pid, vpn, pfn, buckets_[idx]};
    buckets_[idx] = new_node;
}

bool InvertedPageTable::remove(proc_id_t pid, vpn_t vpn) {
    int idx = hash(pid, vpn);
    Node* current = buckets_[idx];
    Node* prev = nullptr;

    while (current != nullptr) {
        if (current->pid == pid && current->vpn == vpn) {
            // Unlink from chain
            if (prev != nullptr) {
                prev->next = current->next;
            } else {
                buckets_[idx] = current->next;
            }
            delete current;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

void InvertedPageTable::print_bucket(int index, std::ostream& out) const {
    if (index < 0 || index >= bucket_count_) {
        out << "   [ERROR] Invalid bucket index: " << index << "\n";
        return;
    }

    Node* current = buckets_[index];
    if (current == nullptr) {
        out << "      └── [EMPTY]\n";
        return;
    }

    int step = 1;
    while (current != nullptr) {
        out << "      └── Node " << step++
            << ": [PID:" << current->pid
            << ", VPN:" << current->vpn
            << ", PFN:" << current->pfn << "]\n";
        current = current->next;
    }
}

} // namespace paging
