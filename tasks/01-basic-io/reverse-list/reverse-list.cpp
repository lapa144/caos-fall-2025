#include "reverse-list.hpp"
#include <unused.hpp>  // TODO: remove before flight.

ListNode* Reverse(ListNode* node) {
    ListNode *prev, *next;
    prev = nullptr;
    while (node) {
        next = node->next;
        node->next = prev;
        prev = node;
        node = next;
    }
    return prev;
}
