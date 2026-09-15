#include <stdio.h>
#include <stdlib.h>

 struct ListNode {
     int val;
     struct ListNode *next;
 };

struct ListNode* create_node(int val) {
	struct ListNode* node = malloc(sizeof(struct ListNode));
	if (!node) return NULL;
	node->val = val;
	node->next = NULL;
	return node;
}

struct ListNode* add_two_numbers(struct ListNode* l1, struct ListNode* l2) {
	struct ListNode* dhead = malloc(sizeof(struct ListNode));
	dhead->val = 0;
	dhead->next = NULL;
	struct ListNode* tail = dhead;
	int carry = 0;
	int d1, d2, sum, d;
	
	while (l1 != NULL || l2 != NULL || carry != 0) {
		d1 = (l1 != NULL) ? l1->val : 0;
		d2 = (l2 != NULL) ? l2->val : 0;
		sum = d1 + d2 + carry;
		d = sum % 10;
		carry = sum / 10;
		
		struct ListNode* new_node = malloc(sizeof(struct ListNode));
		new_node->val = d;
		new_node->next = NULL;
		tail->next = new_node;
		tail = tail->next;
		
		l1 = (l1 != NULL) ? l1->next : NULL;
		l2 = (l2 != NULL) ? l2->next : NULL;
	}
	
	struct ListNode* result = dhead->next;
	free(dhead);
	
	return result;
}

void free_list(struct ListNode* head) {
	while (head != NULL) {
		struct ListNode* next = head->next;
		free(head);
		head = next;
	}
}

int main() {
	struct ListNode* l1 = create_node(2);
	l1->next = create_node(6);
	l1->next->next = create_node(9);
		
	struct ListNode* l2 = create_node(2);
	l2->next = create_node(6);
	l2->next->next = create_node(9);
	
	struct ListNode* res = add_two_numbers(l1, l2);
	
	struct ListNode* p = res;
	while (p != NULL) {
        printf("%d ", p->val);
        p = p->next;
    }
    printf("\n");
    
 	free_list(res);
 	free_list(l1);
 	free_list(l2);  
    
	return 0;
}