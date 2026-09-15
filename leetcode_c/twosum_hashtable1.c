#include <stdio.h>
#include <stdlib.h>

#define TABLE_SIZE 10000

typedef struct {
	int key;
	int value;
} Pair;

typedef struct {
	Pair* table[TABLE_SIZE];
} HashMap;


// Simple hash function
int hash(int key) {
	return abs(key) % TABLE_SIZE;
}

HashMap* createHashMap() {
	HashMap* map = (HashMap*)malloc(sizeof(HashMap));
	for (int i = 0; i < TABLE_SIZE; i++) map->table[i] = NULL;
	return map;
}

void insert(HashMap* map, int key, int value) {
	int index = hash(key);
	while (map->table[index] != NULL) index = (index + 1) % TABLE_SIZE;
	map->table[index] = (Pair*)malloc(sizeof(Pair));
	map->table[index]->key = key;
	map->table[index]->value = value;
}

int find(HashMap* map, int key) {
	int index = hash(key);
	int start = index;
	while (map->table[index] != NULL) {
		if (map->table[index]->key == key)
			return map->table[index]->value;
		index = (index + 1) % TABLE_SIZE;
		if (index == start) break; // avoid infinite loop
	}
	return -1; // Not found
}

int* twoSum(int* nums, int numsSize, int target, int* returnSize) {
	HashMap* map = createHashMap();
	int* result = (int*)malloc(2 * sizeof(int));

	for (int i = 0; i < numsSize; i++) {
		int complement = target - nums[i];
		int index = find(map, complement);
		if (index != -1) {
			result[0] = index;
			result[1] = i;
			*returnSize = 2;
			return result;
		}
		insert(map, nums[i], i);
	}
	*returnSize = 0;
	return NULL;
}

int main() {
	int nums[] = {2, 7, 11, 15};
	int target = 9;
	int returnSize;
	int* res = twoSum(nums, 4, target, &returnSize);
	if (res != NULL) {
		printf("[%d, %d]\n", res[0], res[1]);
		free(res);
	}
	return 0;
}
