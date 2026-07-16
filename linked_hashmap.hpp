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
	/**
	 * the internal type of data.
	 * it should have a default constructor, a copy constructor.
	 * You can use sjtu::linked_hashmap as value_type by typedef.
	 */
	typedef pair<const Key, T> value_type;

private:
	struct Node {
		value_type data;
		Node* prev;
		Node* next;
		Node* hash_next;

		Node(const Key& k, const T& v) : data(k, v), prev(nullptr), next(nullptr), hash_next(nullptr) {}
		Node(const value_type& val) : data(val), prev(nullptr), next(nullptr), hash_next(nullptr) {}
	};

	Node* head;
	Node* tail;
	Node** buckets;
	size_t bucket_count;
	size_t element_count;
	float load_factor;
	Hash hash_func;
	Equal equal_func;

	static const size_t INITIAL_CAPACITY = 16;
	static constexpr float DEFAULT_LOAD_FACTOR = 0.75f;

	void resize() {
		size_t new_capacity = bucket_count * 2;
		Node** new_buckets = new Node*[new_capacity];
		for (size_t i = 0; i < new_capacity; ++i) {
			new_buckets[i] = nullptr;
		}

		for (Node* node = head; node != nullptr; node = node->next) {
			size_t hash_val = hash_func(node->data.first);
			size_t idx = hash_val % new_capacity;
			node->hash_next = new_buckets[idx];
			new_buckets[idx] = node;
		}

		delete[] buckets;
		buckets = new_buckets;
		bucket_count = new_capacity;
	}

	void init() {
		bucket_count = INITIAL_CAPACITY;
		buckets = new Node*[bucket_count];
		for (size_t i = 0; i < bucket_count; ++i) {
			buckets[i] = nullptr;
		}
		head = nullptr;
		tail = nullptr;
		element_count = 0;
		load_factor = DEFAULT_LOAD_FACTOR;
	}

	void destroy() {
		Node* cur = head;
		while (cur != nullptr) {
			Node* next = cur->next;
			delete cur;
			cur = next;
		}
		delete[] buckets;
		buckets = nullptr;
		head = nullptr;
		tail = nullptr;
		element_count = 0;
		bucket_count = 0;
	}

	void copy_from(const linked_hashmap& other) {
		init();
		bucket_count = other.bucket_count;
		delete[] buckets;
		buckets = new Node*[bucket_count];
		for (size_t i = 0; i < bucket_count; ++i) {
			buckets[i] = nullptr;
		}
		load_factor = other.load_factor;

		for (Node* node = other.head; node != nullptr; node = node->next) {
			Node* new_node = new Node(node->data);
			if (head == nullptr) {
				head = tail = new_node;
			} else {
				tail->next = new_node;
				new_node->prev = tail;
				tail = new_node;
			}

			size_t hash_val = hash_func(new_node->data.first);
			size_t idx = hash_val % bucket_count;
			new_node->hash_next = buckets[idx];
			buckets[idx] = new_node;
		}
		element_count = other.element_count;
	}

	Node* find_node(const Key& key) const {
		size_t hash_val = hash_func(key);
		size_t idx = hash_val % bucket_count;
		Node* node = buckets[idx];
		while (node != nullptr) {
			if (equal_func(node->data.first, key)) {
				return node;
			}
			node = node->hash_next;
		}
		return nullptr;
	}

	void erase_node(Node* node) {
		if (node == nullptr) return;

		size_t hash_val = hash_func(node->data.first);
		size_t idx = hash_val % bucket_count;
		if (buckets[idx] == node) {
			buckets[idx] = node->hash_next;
		} else {
			Node* prev_node = buckets[idx];
			while (prev_node != nullptr && prev_node->hash_next != node) {
				prev_node = prev_node->hash_next;
			}
			if (prev_node != nullptr) {
				prev_node->hash_next = node->hash_next;
			}
		}

		if (node->prev != nullptr) {
			node->prev->next = node->next;
		} else {
			head = node->next;
		}
		if (node->next != nullptr) {
			node->next->prev = node->prev;
		} else {
			tail = node->prev;
		}

		delete node;
		--element_count;
	}

public:
	/**
	 * see BidirectionalIterator at CppReference for help.
	 *
	 * if there is anything wrong throw invalid_iterator.
	 *     like it = linked_hashmap.begin(); --it;
	 *       or it = linked_hashmap.end(); ++end();
	 */
	class const_iterator;
	class iterator {
		friend class const_iterator;
		friend class linked_hashmap;
	private:
		Node* node;
		const linked_hashmap* container;
	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		iterator() : node(nullptr), container(nullptr) {}
		iterator(Node* n, const linked_hashmap* c) : node(n), container(c) {}
		iterator(const iterator& other) : node(other.node), container(other.container) {}

		iterator operator++(int) {
			if (node == nullptr || container == nullptr) {
				throw invalid_iterator();
			}
			iterator tmp(*this);
			node = node->next;
			return tmp;
		}

		iterator& operator++() {
			if (node == nullptr || container == nullptr) {
				throw invalid_iterator();
			}
			node = node->next;
			return *this;
		}

		iterator operator--(int) {
			if (container == nullptr) {
				throw invalid_iterator();
			}
			iterator tmp(*this);
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev;
			}
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return tmp;
		}

		iterator& operator--() {
			if (container == nullptr) {
				throw invalid_iterator();
			}
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev;
			}
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return *this;
		}

		value_type& operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return node->data;
		}

		bool operator==(const iterator& rhs) const {
			return node == rhs.node && container == rhs.container;
		}

		bool operator==(const const_iterator& rhs) const {
			return node == rhs.node && container == rhs.container;
		}

		bool operator!=(const iterator& rhs) const {
			return node != rhs.node || container != rhs.container;
		}

		bool operator!=(const const_iterator& rhs) const {
			return node != rhs.node || container != rhs.container;
		}

		value_type* operator->() const noexcept {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return &(node->data);
		}

		Node* get_node() const { return node; }
		const linked_hashmap* get_container() const { return container; }
	};

	class const_iterator {
		friend class iterator;
		friend class linked_hashmap;
	private:
		Node* node;
		const linked_hashmap* container;
	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = const value_type*;
		using reference = const value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		const_iterator() : node(nullptr), container(nullptr) {}
		const_iterator(Node* n, const linked_hashmap* c) : node(n), container(c) {}
		const_iterator(const const_iterator& other) : node(other.node), container(other.container) {}
		const_iterator(const iterator& other) : node(other.get_node()), container(other.get_container()) {}

		const_iterator operator++(int) {
			if (node == nullptr || container == nullptr) {
				throw invalid_iterator();
			}
			const_iterator tmp(*this);
			node = node->next;
			return tmp;
		}

		const_iterator& operator++() {
			if (node == nullptr || container == nullptr) {
				throw invalid_iterator();
			}
			node = node->next;
			return *this;
		}

		const_iterator operator--(int) {
			if (container == nullptr) {
				throw invalid_iterator();
			}
			const_iterator tmp(*this);
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev;
			}
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return tmp;
		}

		const_iterator& operator--() {
			if (container == nullptr) {
				throw invalid_iterator();
			}
			if (node == nullptr) {
				node = container->tail;
			} else {
				node = node->prev;
			}
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return *this;
		}

		const value_type& operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return node->data;
		}

		bool operator==(const const_iterator& rhs) const {
			return node == rhs.node && container == rhs.container;
		}

		bool operator==(const iterator& rhs) const {
			return node == rhs.get_node() && container == rhs.get_container();
		}

		bool operator!=(const const_iterator& rhs) const {
			return node != rhs.node || container != rhs.container;
		}

		bool operator!=(const iterator& rhs) const {
			return node != rhs.get_node() || container != rhs.get_container();
		}

		const value_type* operator->() const noexcept {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return &(node->data);
		}

		Node* get_node() const { return node; }
		const linked_hashmap* get_container() const { return container; }
	};

	/**
	 * TODO two constructors
	 */
	linked_hashmap() {
		init();
	}
	linked_hashmap(const linked_hashmap& other) {
		copy_from(other);
	}

	/**
	 * TODO assignment operator
	 */
	linked_hashmap& operator=(const linked_hashmap& other) {
		if (this != &other) {
			destroy();
			copy_from(other);
		}
		return *this;
	}

	/**
	 * TODO Destructors
	 */
	~linked_hashmap() {
		destroy();
	}

	/**
	 * TODO
	 * access specified element with bounds checking
	 * Returns a reference to the mapped value of the element with key equivalent to key.
	 * If no such element exists, an exception of type `index_out_of_bound'
	 */
	T& at(const Key& key) {
		Node* node = find_node(key);
		if (node == nullptr) {
			throw index_out_of_bound();
		}
		return node->data.second;
	}
	const T& at(const Key& key) const {
		Node* node = find_node(key);
		if (node == nullptr) {
			throw index_out_of_bound();
		}
		return node->data.second;
	}

	/**
	 * TODO
	 * access specified element
	 * Returns a reference to the value that is mapped to a key equivalent to key,
	 *   performing an insertion if such key does not already exist.
	 */
	T& operator[](const Key& key) {
		Node* node = find_node(key);
		if (node != nullptr) {
			return node->data.second;
		}

		if (element_count >= static_cast<size_t>(bucket_count * load_factor)) {
			resize();
		}

		Node* new_node = new Node(key, T());

		size_t hash_val = hash_func(key);
		size_t idx = hash_val % bucket_count;
		new_node->hash_next = buckets[idx];
		buckets[idx] = new_node;

		if (head == nullptr) {
			head = tail = new_node;
		} else {
			tail->next = new_node;
			new_node->prev = tail;
			tail = new_node;
		}
		++element_count;
		return new_node->data.second;
	}

	/**
	 * behave like at() throw index_out_of_bound if such key does not exist.
	 */
	const T& operator[](const Key& key) const {
		Node* node = find_node(key);
		if (node == nullptr) {
			throw index_out_of_bound();
		}
		return node->data.second;
	}

	/**
	 * return a iterator to the beginning
	 */
	iterator begin() {
		return iterator(head, this);
	}
	const_iterator cbegin() const {
		return const_iterator(head, this);
	}

	/**
	 * return a iterator to the end
	 * in fact, it returns past-the-end.
	 */
	iterator end() {
		return iterator(nullptr, this);
	}
	const_iterator cend() const {
		return const_iterator(nullptr, this);
	}

	/**
	 * checks whether the container is empty
	 * return true if empty, otherwise false.
	 */
	bool empty() const {
		return element_count == 0;
	}

	/**
	 * returns the number of elements.
	 */
	size_t size() const {
		return element_count;
	}

	/**
	 * clears the contents
	 */
	void clear() {
		Node* cur = head;
		while (cur != nullptr) {
			Node* next = cur->next;
			delete cur;
			cur = next;
		}
		head = nullptr;
		tail = nullptr;
		for (size_t i = 0; i < bucket_count; ++i) {
			buckets[i] = nullptr;
		}
		element_count = 0;
	}

	/**
	 * insert an element.
	 * return a pair, the first of the pair is
	 *   the iterator to the new element (or the element that prevented the insertion),
	 *   the second one is true if insert successfully, or false.
	 */
	pair<iterator, bool> insert(const value_type& value) {
		Node* existing = find_node(value.first);
		if (existing != nullptr) {
			return pair<iterator, bool>(iterator(existing, this), false);
		}

		if (element_count >= static_cast<size_t>(bucket_count * load_factor)) {
			resize();
		}

		Node* new_node = new Node(value);

		size_t hash_val = hash_func(value.first);
		size_t idx = hash_val % bucket_count;
		new_node->hash_next = buckets[idx];
		buckets[idx] = new_node;

		if (head == nullptr) {
			head = tail = new_node;
		} else {
			tail->next = new_node;
			new_node->prev = tail;
			tail = new_node;
		}
		++element_count;
		return pair<iterator, bool>(iterator(new_node, this), true);
	}

	/**
	 * erase the element at pos.
	 *
	 * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
	 */
	void erase(iterator pos) {
		if (pos.get_container() != this || pos.get_node() == nullptr) {
			throw invalid_iterator();
		}
		erase_node(pos.get_node());
	}

	/**
	 * Returns the number of elements with key
	 *   that compares equivalent to the specified argument,
	 *   which is either 1 or 0
	 *     since this container does not allow duplicates.
	 */
	size_t count(const Key& key) const {
		return find_node(key) != nullptr ? 1 : 0;
	}

	/**
	 * Finds an element with key equivalent to key.
	 * key value of the element to search for.
	 * Iterator to an element with key equivalent to key.
	 *   If no such element is found, past-the-end (see end()) iterator is returned.
	 */
	iterator find(const Key& key) {
		Node* node = find_node(key);
		return iterator(node, this);
	}
	const_iterator find(const Key& key) const {
		Node* node = find_node(key);
		return const_iterator(node, this);
	}
};

}

#endif
