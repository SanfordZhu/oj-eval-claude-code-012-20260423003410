/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    /**
     * In linked_hashmap, iteration ordering is differ from map,
     * which is the order in which keys were inserted into the map.
     * You should maintain a doubly-linked list running through all
     * of its entries to keep the correct iteration order.
     *
     * Note that insertion order is not affected if a key is re-inserted
     * into the map.
     */

template<
	class Key,
	class T,
	class Hash = std::hash<Key>,
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	typedef pair<const Key, T> value_type;

private:
	static const size_t DEFAULT_CAPACITY = 1024;
	static const double LOAD_FACTOR;

	struct Node {
		value_type data;
		Node *next_bucket;
		Node *prev_bucket;
		Node *next_list;
		Node *prev_list;
		linked_hashmap *container;

		Node(const Key &k, const T &v, linked_hashmap *c = nullptr)
			: data(k, v), next_bucket(nullptr), prev_bucket(nullptr),
			  next_list(nullptr), prev_list(nullptr), container(c) {}

		Node(const value_type &v, linked_hashmap *c = nullptr)
			: data(v), next_bucket(nullptr), prev_bucket(nullptr),
			  next_list(nullptr), prev_list(nullptr), container(c) {}
	};

	Node **buckets;
	size_t capacity;
	size_t num_elements;
	Node *head;
	Node *tail;
	Hash hash_func;
	Equal equal_func;

	size_t get_bucket_index(const Key &key) const {
		return hash_func(key) & (capacity - 1);
	}

	void init() {
		buckets = new Node*[capacity];
		for (size_t i = 0; i < capacity; ++i) {
			buckets[i] = nullptr;
		}
		num_elements = 0;
		head = tail = nullptr;
	}

	void clear_nodes() {
		for (size_t i = 0; i < capacity; ++i) {
			Node *curr = buckets[i];
			while (curr != nullptr) {
				Node *temp = curr;
				curr = curr->next_bucket;
				delete temp;
			}
		}
	}

	void rehash(size_t new_capacity) {
		Node **old_buckets = buckets;
		size_t old_capacity = capacity;

		buckets = new Node*[new_capacity];
		capacity = new_capacity;
		for (size_t i = 0; i < capacity; ++i) {
			buckets[i] = nullptr;
		}

		for (size_t i = 0; i < old_capacity; ++i) {
			Node *curr = old_buckets[i];
			while (curr != nullptr) {
				Node *next = curr->next_bucket;
				size_t new_index = get_bucket_index(curr->data.first);

				curr->next_bucket = buckets[new_index];
				curr->prev_bucket = nullptr;
				if (buckets[new_index] != nullptr) {
					buckets[new_index]->prev_bucket = curr;
				}
				buckets[new_index] = curr;

				curr = next;
			}
		}

		delete[] old_buckets;
	}

	void check_rehash() {
		if (num_elements >= capacity * LOAD_FACTOR) {
			rehash(capacity * 2);
		}
	}

	void remove_from_list(Node *node) {
		if (node->prev_list != nullptr) {
			node->prev_list->next_list = node->next_list;
		} else {
			head = node->next_list;
		}
		if (node->next_list != nullptr) {
			node->next_list->prev_list = node->prev_list;
		} else {
			tail = node->prev_list;
		}
	}

	void append_to_list(Node *node) {
		node->prev_list = tail;
		node->next_list = nullptr;
		if (tail != nullptr) {
			tail->next_list = node;
		} else {
			head = node;
		}
		tail = node;
	}

public:
	class const_iterator;
	class iterator {
	private:
		Node *node;
		linked_hashmap *container;

	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::output_iterator_tag;

		iterator() : node(nullptr), container(nullptr) {}

		iterator(Node *n, linked_hashmap *c) : node(n), container(c) {}

		iterator(const iterator &other) : node(other.node), container(other.container) {}

		iterator operator++(int) {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			iterator temp = *this;
			node = node->next_list;
			return temp;
		}

		iterator & operator++() {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			node = node->next_list;
			return *this;
		}

		iterator operator--(int) {
			if (container == nullptr || node == container->head) {
				throw invalid_iterator();
			}
			iterator temp = *this;
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev_list;
			}
			return temp;
		}

		iterator & operator--() {
			if (container == nullptr || node == container->head) {
				throw invalid_iterator();
			}
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev_list;
			}
			return *this;
		}

		value_type & operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return node->data;
		}

		bool operator==(const iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator!=(const iterator &rhs) const {
			return node != rhs.node;
		}

		bool operator!=(const const_iterator &rhs) const {
			return node != rhs.node;
		}

		value_type* operator->() const noexcept {
			return &(node->data);
		}

		friend class linked_hashmap;
		friend class const_iterator;
	};

	class const_iterator {
	private:
		const Node *node;
		const linked_hashmap *container;

	public:
		const_iterator() : node(nullptr), container(nullptr) {}

		const_iterator(const Node *n, const linked_hashmap *c) : node(n), container(c) {}

		const_iterator(const const_iterator &other) : node(other.node), container(other.container) {}

		const_iterator(const iterator &other) : node(other.node), container(other.container) {}

		const_iterator operator++(int) {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			const_iterator temp = *this;
			node = node->next_list;
			return temp;
		}

		const_iterator & operator++() {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			node = node->next_list;
			return *this;
		}

		const_iterator operator--(int) {
			if (container == nullptr || node == container->head) {
				throw invalid_iterator();
			}
			const_iterator temp = *this;
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev_list;
			}
			return temp;
		}

		const_iterator & operator--() {
			if (container == nullptr || node == container->head) {
				throw invalid_iterator();
			}
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev_list;
			}
			return *this;
		}

		const value_type & operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return node->data;
		}

		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator==(const iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator!=(const const_iterator &rhs) const {
			return node != rhs.node;
		}

		bool operator!=(const iterator &rhs) const {
			return node != rhs.node;
		}

		const value_type* operator->() const noexcept {
			return &(node->data);
		}

		friend class linked_hashmap;
	};

	linked_hashmap() : capacity(DEFAULT_CAPACITY) {
		init();
	}

	linked_hashmap(const linked_hashmap &other) : capacity(other.capacity), hash_func(other.hash_func), equal_func(other.equal_func) {
		init();
		for (const_iterator it = other.cbegin(); it != other.cend(); ++it) {
			insert(*it);
		}
	}

	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			clear();
			delete[] buckets;
			capacity = other.capacity;
			hash_func = other.hash_func;
			equal_func = other.equal_func;
			init();
			for (const_iterator it = other.cbegin(); it != other.cend(); ++it) {
				insert(*it);
			}
		}
		return *this;
	}

	~linked_hashmap() {
		clear_nodes();
		delete[] buckets;
	}

	T & at(const Key &key) {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return curr->data.second;
			}
			curr = curr->next_bucket;
		}
		throw index_out_of_bound();
	}

	const T & at(const Key &key) const {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return curr->data.second;
			}
			curr = curr->next_bucket;
		}
		throw index_out_of_bound();
	}

	T & operator[](const Key &key) {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return curr->data.second;
			}
			curr = curr->next_bucket;
		}
		pair<iterator, bool> result = insert(value_type(key, T()));
		return result.first->second;
	}

	const T & operator[](const Key &key) const {
		return at(key);
	}

	iterator begin() {
		return iterator(head, this);
	}

	const_iterator cbegin() const {
		return const_iterator(head, this);
	}

	iterator end() {
		return iterator(nullptr, this);
	}

	const_iterator cend() const {
		return const_iterator(nullptr, this);
	}

	bool empty() const {
		return num_elements == 0;
	}

	size_t size() const {
		return num_elements;
	}

	void clear() {
		clear_nodes();
		for (size_t i = 0; i < capacity; ++i) {
			buckets[i] = nullptr;
		}
		num_elements = 0;
		head = tail = nullptr;
	}

	pair<iterator, bool> insert(const value_type &value) {
		size_t index = get_bucket_index(value.first);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, value.first)) {
				return pair<iterator, bool>(iterator(curr, this), false);
			}
			curr = curr->next_bucket;
		}

		Node *new_node = new Node(value, this);
		new_node->next_bucket = buckets[index];
		if (buckets[index] != nullptr) {
			buckets[index]->prev_bucket = new_node;
		}
		buckets[index] = new_node;

		append_to_list(new_node);

		++num_elements;
		check_rehash();

		return pair<iterator, bool>(iterator(new_node, this), true);
	}

	void erase(iterator pos) {
		if (pos.node == nullptr || pos.container != this) {
			throw invalid_iterator();
		}

		Node *node = pos.node;

		size_t index = get_bucket_index(node->data.first);
		if (node->prev_bucket != nullptr) {
			node->prev_bucket->next_bucket = node->next_bucket;
		} else {
			buckets[index] = node->next_bucket;
		}
		if (node->next_bucket != nullptr) {
			node->next_bucket->prev_bucket = node->prev_bucket;
		}

		remove_from_list(node);

		delete node;
		--num_elements;
	}

	size_t count(const Key &key) const {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return 1;
			}
			curr = curr->next_bucket;
		}
		return 0;
	}

	iterator find(const Key &key) {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return iterator(curr, this);
			}
			curr = curr->next_bucket;
		}
		return end();
	}

	const_iterator find(const Key &key) const {
		size_t index = get_bucket_index(key);
		Node *curr = buckets[index];
		while (curr != nullptr) {
			if (equal_func(curr->data.first, key)) {
				return const_iterator(curr, this);
			}
			curr = curr->next_bucket;
		}
		return cend();
	}
};

template<class Key, class T, class Hash, class Equal>
const double linked_hashmap<Key, T, Hash, Equal>::LOAD_FACTOR = 0.75;

}

#endif
