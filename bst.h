#ifndef BST_H
#define BST_H

#include <stdbool.h>

/* Fixed 7-node Binary Search Tree size used across all three traversal missions */
#define BST_NODE_COUNT 7

/*
 * Binary Search Tree node structure.
 * Demonstrates dynamic memory allocation, self-referential struct pointers,
 * and standard BST ordering (left < value < right).
 */
typedef struct BSTNode {
    char label;             /* Academic node identifier: 'A' through 'G' */
    int value;              /* Numerical BST key used for insertion and ordering */
    struct BSTNode *left;   /* Pointer to left child (smaller values) */
    struct BSTNode *right;  /* Pointer to right child (larger values) */
} BSTNode;

/* Single entry produced by recursive traversal functions */
typedef struct TraversalItem {
    char label;
    int value;
} TraversalItem;

/* Allocates and initializes a new BST node on the heap */
BSTNode *createNode(char label, int value);

/* Inserts a node recursively according to BST rules (ignores duplicate values) */
BSTNode *insertBST(BSTNode *root, char label, int value);

/* Constructs the fixed 7-node BST (A:40, B:20, C:60, D:10, E:30, F:50, G:70) */
BSTNode *buildFixedGameBST(void);

/*
 * Generates a fresh, valid 7-node BST with random distinct values and
 * randomized topology (max height <= 4 so it fits cleanly on the map tablet).
 * Avoids repeating prevSignature when prevSignature != 0.
 */
BSTNode *buildRandomGameBST(unsigned int *outSignature, unsigned int prevSignature);

/* Computes tree height (empty = 0, single node = 1) */
int getBSTHeight(const BSTNode *root);

/* Counts nodes recursively */
int countBSTNodes(const BSTNode *root);

/* Verifies strict BST ordering invariant recursively (all left < node < right) */
bool validateBST(const BSTNode *root, int minAllowed, int maxAllowed);

/* Searches for a value recursively in the BST */
BSTNode *searchBST(BSTNode *root, int value);

/* Recursive Pre-order traversal: Root -> Left -> Right */
void preorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount);

/* Recursive In-order traversal: Left -> Root -> Right (ascending numerical order) */
void inorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount);

/* Recursive Post-order traversal: Left -> Right -> Root (Root visited last) */
void postorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount);

/* Frees every allocated node in post-order to prevent memory leaks */
void freeBST(BSTNode *root);

#endif /* BST_H */
