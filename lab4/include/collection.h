#ifndef TABLE_COLLECTION_H
#define TABLE_COLLECTION_H
#include <string>
#include <stdexcept>
#include <utility>
#include <fstream>
#include <limits>
#include <filesystem>
#include <memory>
#include <algorithm>


template <typename Key, typename Value>
class BinaryTree {
    public:
        BinaryTree() = default;
        BinaryTree(const BinaryTree& other);
        ~BinaryTree();
        
        void addNode(const Key& key, const Value& value);
        BinaryTree<Key, Value>& operator<<(
            const std::pair<Key, Value>& newItem);
        Value& operator[](const Key& key);
        const Value& operator[](const Key& key) const;
        bool operator==(const BinaryTree<Key, Value>& other) const;
        BinaryTree<Key, Value> operator&&(
            const BinaryTree<Key, Value>& other) const;
        BinaryTree<Key, Value>& operator=(
            const BinaryTree<Key, Value>& other);
        bool remove(const Key& key);
        void clearAll();
        size_t getSize() const;
        bool isKeyExist(const Key& key) const;
        void saveToFile(const std::filesystem::path& fileName) const;
        void loadFromFile(const std::filesystem::path& fileName);
        template <typename Visitor>
        void forEach(Visitor visitor) const;

    private:
        struct Node{
            Key key;
            Value value;
            Node* left = nullptr;
            Node* right = nullptr;
            Node(const Key& newKey, const Value& newValue)
            : key(newKey), value(newValue) {}
        };
        Node* root_ = nullptr;
        size_t size_ = 0;

        void deleteNodes(Node* node);
        Node* findByKey(const Key& key) const;
        bool findParentByKey(const Key& key, Node*& parent,
                             int& childType) const;
        Node* copyNodes(const Node* node);
        template <typename Visitor>
        size_t visitCommonValues(const BinaryTree& other,
                                 Visitor visitor) const;
        template <typename Visitor>
        static void visitNodes(const Node* node, Visitor& visitor);

};

// Конструктор копирования
template <typename Key, typename Value>
BinaryTree<Key, Value>::BinaryTree(const BinaryTree& other){
    size_ = other.size_;
    root_ = copyNodes(other.root_);
}


// Деструктор
template <typename Key, typename Value>
BinaryTree<Key, Value>::~BinaryTree(){
    deleteNodes(root_);
}

// Методы для работы с коллекцией
template <typename Key, typename Value>
bool BinaryTree<Key, Value>::remove(const Key& key){
    Node* parentNode = nullptr;
    int childType = 0;
    if (!findParentByKey(key, parentNode, childType)) return false;

    Node*& place = (childType == 0) ? root_
                 : (childType == -1 ? parentNode->left : parentNode->right);
    Node* target = place;

    if (target->right == nullptr){
        place = target->left;
    } else if (target->left == nullptr){
        place = target->right;
    } else{
        Node* successorParent = target;
        Node* successor = target->right;
        while (successor->left != nullptr){
            successorParent = successor;
            successor = successor->left;
        }
        if (successorParent == target){
            successorParent->right = successor->right;
        } else{
            successorParent->left = successor->right;
        }
        successor->left = target->left;
        successor->right = target->right;
        place = successor;
    }
    delete target;
    --size_;
    return true;
}

template <typename Key, typename Value>
void BinaryTree<Key, Value>::clearAll(){
    deleteNodes(root_);
    root_ = nullptr;
    size_ = 0;
}

template <typename Key, typename Value>
size_t BinaryTree<Key, Value>::getSize() const {
    return size_;
}

template <typename Key, typename Value>
bool BinaryTree<Key, Value>::isKeyExist(const Key& key) const {
    Node* curr = root_;
    while (curr != nullptr && !(curr->key == key)){
        if (key < curr->key) curr = curr->left;
        else curr = curr->right;
    }
    return curr != nullptr;
}

template <typename Key, typename Value>
void BinaryTree<Key, Value>::saveToFile(
    const std::filesystem::path& fileName) const {
    std::ofstream out(fileName);
    if (!out){
        throw std::runtime_error("Cannot open file");
    }
    out << "BINARY_TREE " << size_ << '\n';
    this->forEach([&](const Key& key, const Value& value){
        out << key << '\n'
        << value << '\n';
    });
    out.close();
    if (!out){
        throw std::runtime_error("Cannot write file");
    }
}

template <typename Key, typename Value>
void BinaryTree<Key, Value>::loadFromFile(
    const std::filesystem::path& fileName){
    std::ifstream in(fileName);
    if (!in){
        throw std::runtime_error("Cannot open file");
    }
    std::string header;
    long long count = 0;
    if (!(in >> header >> count) || header != "BINARY_TREE" || count < 0
        || static_cast<unsigned long long>(count)
            > std::numeric_limits<size_t>::max()){
        throw std::runtime_error("Incorrect file format");
    }
    BinaryTree<Key, Value> tempTree;
    for (long long i = 0; i < count; ++i){
        Key key;
        Value value;
        if (!(in >> key >> value)){
            throw std::runtime_error("Incorrect file format");
        }
        tempTree.addNode(key, value);
    }
    if (!in.eof()){
        in >> std::ws;
    }
    if (in.bad() || !in.eof()){
        throw std::runtime_error("Incorrect file format");
    }
    std::swap(root_, tempTree.root_);
    std::swap(size_, tempTree.size_);
}


// Операторы
template <typename Key, typename Value>
BinaryTree<Key, Value>& BinaryTree<Key, Value>::operator<<(
    const std::pair<Key, Value>& newItem){
    addNode(newItem.first, newItem.second);
    return *this;
}

template <typename Key, typename Value>
Value& BinaryTree<Key, Value>::operator[](const Key& key){
    Node* resultNode = findByKey(key);
    if (resultNode == nullptr) throw std::out_of_range("Key not found");
    return resultNode->value;
}

template <typename Key, typename Value>
const Value& BinaryTree<Key, Value>::operator[](const Key& key) const {
    const Node* resultNode = findByKey(key);
    if (resultNode == nullptr) throw std::out_of_range("Key not found");
    return resultNode->value;
}

template <typename Key, typename Value>
bool BinaryTree<Key, Value>::operator==(
    const BinaryTree<Key, Value>& other) const {
    if (size_ != other.size_) return false;
    return visitCommonValues(other, [](const Key&, const Value&){}) == size_;
}

template <typename Key, typename Value>
BinaryTree<Key, Value> BinaryTree<Key, Value>::operator&&(
    const BinaryTree<Key, Value>& other) const {
    BinaryTree<Key, Value> result;
    visitCommonValues(other, [&](const Key& key, const Value& value){
        result.addNode(key, value);
    });
    return result;
}

template <typename Key, typename Value>
template <typename Visitor>
size_t BinaryTree<Key, Value>::visitCommonValues(
    const BinaryTree& other, Visitor visitor) const {
    auto unmatched = std::make_unique<const Value*[]>(other.size_);
    size_t remaining = 0;
    other.forEach([&](const Key&, const Value& value){
        unmatched[remaining++] = &value;
    });

    size_t matchedCount = 0;
    forEach([&](const Key& key, const Value& value){
        auto end = unmatched.get() + remaining;
        auto match = std::find_if(unmatched.get(), end,
            [&](const Value* candidate){ return value == *candidate; });
        if (match == end) return;

        visitor(key, value);
        *match = unmatched[--remaining];
        ++matchedCount;
    });
    return matchedCount;
}

template <typename Key, typename Value>
BinaryTree<Key, Value>& BinaryTree<Key, Value>::operator=(
    const BinaryTree<Key, Value>& other){
    BinaryTree<Key, Value> copy(other);
    std::swap(root_, copy.root_);
    std::swap(size_, copy.size_);
    return *this;
}

// Вспомогательные функции
template<typename Key, typename Value>
void BinaryTree<Key, Value>::deleteNodes(Node* node){
    if (node == nullptr){
        return;
    }
    deleteNodes(node->right);
    deleteNodes(node->left);
    delete node;
}

template<typename Key, typename Value>
void BinaryTree<Key, Value>::addNode(
    const Key& key, const Value& value){
    Node** curr = &root_;
    while (*curr != nullptr){
        if ((*curr)->key == key){
            throw std::invalid_argument("Key already exists");
        }
        if (key < (*curr)->key) curr = &(*curr)->left;
        else curr = &(*curr)->right;
    }
    *curr = new Node(key, value);
    ++size_;
}

template<typename Key, typename Value>
typename BinaryTree<Key, Value>::Node* BinaryTree<Key, Value>::findByKey(
    const Key& key) const{
    Node* curr = root_;
    while (curr != nullptr && !(key == curr->key)){
        if (key < curr->key) curr = curr->left;
        else curr = curr->right;
    }
    return curr;
}

template<typename Key, typename Value>
bool BinaryTree<Key, Value>::findParentByKey(
    const Key& key, Node*& parent, int& childType) const {
    parent = nullptr;
    childType = 0;
    Node* curr = root_;
    while (curr != nullptr && !(curr->key == key)){
        parent = curr;
        if (key < curr->key){
            curr = curr->left;
            childType = -1;
        } else{
            curr = curr->right;
            childType = 1;
        }
    }
    return curr != nullptr;
}

template <typename Key, typename Value>
typename BinaryTree<Key, Value>::Node* BinaryTree<Key, Value>::copyNodes(
    const BinaryTree<Key, Value>::Node* node){
    if (node == nullptr){
        return nullptr;
    }
    Node* copyOfNode = new Node(node->key, node->value);
    try {
        copyOfNode->left = copyNodes(node->left);
        copyOfNode->right = copyNodes(node->right);
    } catch (...){
        deleteNodes(copyOfNode);
        throw;
    }
    return copyOfNode;
}

template <typename Key, typename Value>
template <typename Visitor>
void BinaryTree<Key, Value>::forEach(Visitor visitor) const {
    visitNodes(root_, visitor);
}

template <typename Key, typename Value>
template <typename Visitor>
void BinaryTree<Key, Value>::visitNodes(
    const BinaryTree<Key, Value>::Node* node, Visitor& visitor){
    if (node == nullptr) return;
    visitNodes(node->left, visitor);
    visitor(node->key, node->value);
    visitNodes(node->right, visitor);
}
#endif //TABLE_COLLECTION_H_