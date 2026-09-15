#include <stdio.h>
#include <string.h>

int lengthOfLongestSubstring(char *s) {
    int n = strlen(s);
    int maxLength = 0;

    // Stores the last seen index of each ASCII character
    int charIndex[128];
    for (int i = 0; i < 128; i++) {
        charIndex[i] = -1;
    }

    int left = 0;

    for (int right = 0; right < n; right++) {
        char currentChar = s[right];

        // If character was seen inside the current window
        if (charIndex[(int)currentChar] >= left) {
            left = charIndex[(int)currentChar] + 1;
        }

        // Update last seen index
        charIndex[(int)currentChar] = right;

        // Update max length
        int windowLength = right - left + 1;
        if (windowLength > maxLength) {
            maxLength = windowLength;
        }
    }

    return maxLength;
}

int main() {
    char s1[] = "abcabcbb";
    char s2[] = "bbbbb";
    char s3[] = "pwwkew";

    printf("%d\n", lengthOfLongestSubstring(s1)); // Output: 3
    printf("%d\n", lengthOfLongestSubstring(s2)); // Output: 1
    printf("%d\n", lengthOfLongestSubstring(s3)); // Output: 3

    return 0;
}
