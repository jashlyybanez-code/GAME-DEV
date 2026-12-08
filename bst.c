#include "bst.h"
#include "raylib.h"
#include <stdlib.h>

BSTNode *createNode(char label, int value) {
    BSTNode *node = (BSTNode *)malloc(sizeof(BSTNode));
    if (!node) {
        return NULL;
    }
    node->label = label;
    node->value = value;
    node->left = NULL;
    node->right = NULL;
    return node;
}

BSTNode *insertBST(BSTNode *root, char label, int value) {
    /* Base case: empty subtree becomes the newly inserted node */
    if (root == NULL) {
        return createNode(label, value);
    }

    /* Standard BST rule: smaller keys go left, larger keys go right */
    if (value < root->value) {
        root->left = insertBST(root->left, label, value);
    } else if (value > root->value) {
        root->right = insertBST(root->right, label, value);
    }
    /* Duplicate values (value == root->value) are ignored to keep keys unique */

    return root;
}

BSTNode *buildFixedGameBST(void) {
    const char labels[BST_NODE_COUNT] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G' };
    const int values[BST_NODE_COUNT]  = {  40,  20,  60,  10,  30,  50,  70 };

    BSTNode *root = NULL;
    for (int i = 0; i < BST_NODE_COUNT; i++) {
        root = insertBST(root, labels[i], values[i]);
    }
    return root;
}

int getBSTHeight(const BSTNode *root) {
    if (root == NULL) return 0;
    int lh = getBSTHeight(root->left);
    int rh = getBSTHeight(root->right);
    return 1 + ((lh > rh) ? lh : rh);
}

int countBSTNodes(const BSTNode *root) {
    if (root == NULL) return 0;
    return 1 + countBSTNodes(root->left) + countBSTNodes(root->right);
}

bool validateBST(const BSTNode *root, int minAllowed, int maxAllowed) {
    if (root == NULL) return true;
    if (root->value <= minAllowed || root->value >= maxAllowed) return false;
    return validateBST(root->left, minAllowed, root->value) &&
           validateBST(root->right, root->value, maxAllowed);
}

static unsigned int ComputePreorderSignature(const BSTNode *root, unsigned int acc) {
    if (root == NULL) return acc * 31u + 7u;
    acc = acc * 131u + (unsigned int)root->value;
    acc = ComputePreorderSignature(root->left, acc);
    acc = ComputePreorderSignature(root->right, acc);
    return acc;
}

BSTNode *buildRandomGameBST(unsigned int *outSignature, unsigned int prevSignature) {
    for (int attempt = 0; attempt < 64; attempt++) {
        int pool[90];
        for (int i = 0; i < 90; i++) pool[i] = 5 + i; /* Distinct values 5..94 */

        /* Fisher-Yates partial shuffle for 7 unique random values */
        int vals[BST_NODE_COUNT];
        for (int i = 0; i < BST_NODE_COUNT; i++) {
            int j = i + GetRandomValue(0, 89 - i);
            int tmp = pool[i];
            pool[i] = pool[j];
            pool[j] = tmp;
            vals[i] = pool[i];
        }

        /* Build candidate BST by inserting the randomized sequence */
        BSTNode *root = NULL;
        for (int i = 0; i < BST_NODE_COUNT; i++) {
            root = insertBST(root, (char)('A' + i), vals[i]);
        }

        /* Ensure readable layout (height <= 4) and distinct from previous playthrough */
        int h = getBSTHeight(root);
        unsigned int sig = ComputePreorderSignature(root, 17u);
        if (h <= 4 && countBSTNodes(root) == BST_NODE_COUNT &&
            validateBST(root, -100000, 100000) &&
            (sig != prevSignature || attempt >= 50)) {
            if (outSignature) *outSignature = sig;
            return root;
        }
        freeBST(root);
    }

    BSTNode *fallback = buildFixedGameBST();
    if (outSignature) *outSignature = ComputePreorderSignature(fallback, 17u);
    return fallback;
}

BSTNode *searchBST(BSTNode *root, int value) {
    if (root == NULL || root->value == value) {
        return root;
    }
    if (value < root->value) {
        return searchBST(root->left, value);
    }
    return searchBST(root->right, value);
}

void preorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount) {
    if (root == NULL || outSeq == NULL || index == NULL || *index >= maxCount) {
        return;
    }
    outSeq[*index].label = root->label;
    outSeq[*index].value = root->value;
    (*index)++;

    preorderTraversal(root->left, outSeq, index, maxCount);
    preorderTraversal(root->right, outSeq, index, maxCount);
}

void inorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount) {
    if (root == NULL || outSeq == NULL || index == NULL || *index >= maxCount) {
        return;
    }
    inorderTraversal(root->left, outSeq, index, maxCount);

    outSeq[*index].label = root->label;
    outSeq[*index].value = root->value;
    (*index)++;

    inorderTraversal(root->right, outSeq, index, maxCount);
}

void postorderTraversal(const BSTNode *root, TraversalItem *outSeq, int *index, int maxCount) {
    if (root == NULL || outSeq == NULL || index == NULL || *index >= maxCount) {
        return;
    }
    postorderTraversal(root->left, outSeq, index, maxCount);
    postorderTraversal(root->right, outSeq, index, maxCount);

    outSeq[*index].label = root->label;
    outSeq[*index].value = root->value;
    (*index)++;
}

void freeBST(BSTNode *root) {
    if (root == NULL) {
        return;
    }
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}
