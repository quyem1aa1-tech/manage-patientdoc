
### `TermTrie` — Hướng dẫn sử dụng nhanh

**1. Khởi tạo:**
```cpp
TermTrie trie;

```

**2. Thêm, kiểm tra và xóa từ khóa:**

```cpp
trie.insert("diabetes");             // Thêm từ khóa vào Trie (tự xử lý trùng lặp)
bool ok = trie.contains("diabetes"); // Kiểm tra từ khóa có tồn tại hay không (true/false)
trie.remove("diabetes");             // Xóa từ khóa khỏi Trie

```

* **`word`**: Từ khóa cần thao tác (`const std::string&`).

**3. Gợi ý từ khóa theo tiền tố (Autocomplete):**

```cpp
std::vector<std::string> matches = trie.findByPrefix("diab");

```

* **`prefix`**: Chuỗi tiền tố chưa hoàn chỉnh (`const std::string&`).
* **Giá trị trả về**: Danh sách `std::vector<std::string>` chứa toàn bộ các từ trong Trie bắt đầu bằng `prefix` (trả về vector rỗng nếu không có từ nào khớp).
