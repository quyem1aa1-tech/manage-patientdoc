### A. `SnippetExtractor.hpp`

**1. Khởi tạo** (tùy chọn kích thước vùng hiển thị và ký tự đánh dấu):
```cpp
SnippetExtractor extractor; // mặc định: 30 ký tự trước, 45 ký tự sau, dấu "[" và "]"
// Hoặc tùy chỉnh: SnippetExtractor extractor(20, 30, "**", "**");

```

**2. Tạo đoạn trích dẫn (snippet)** từ `PatientDoc`, danh sách từ khóa truy vấn đã tách từ, và `ScoredDoc::matched_fields`:

```cpp
std::string snippet = extractor.buildSnippet(doc, query_tokens, scored_doc.matched_fields);

```

* **`doc`**: Bản ghi `PatientDoc` cần trích xuất văn bản.
* **`query_tokens`**: Danh sách các từ khóa/tiền tố đã chuẩn hóa (`std::vector<std::string>`) cần làm nổi bật.
* **`matched_fields`**: Bitmask từ `ScoredDoc::matched_fields` giúp hàm nhảy thẳng tới trường dữ liệu đã khớp.
* **Giá trị trả về**: Chuỗi con đã được làm nổi bật quanh vị trí khớp đầu tiên (ví dụ: `"...history of [diabetes] [type] 2..."`), hoặc chuỗi rỗng `""` nếu không khớp / truy vấn trống.


### B. `TermTrie.hpp`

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


### C. `TopKRanker`

**1. Khởi tạo** (tùy chọn trọng số cho các trường `name`, `diagnosis`, `notes`):
```cpp
TopKRanker ranker; // mặc định: w_name = 3.0, w_diag = 2.0, w_notes = 1.0
// Hoặc tùy chỉnh: TopKRanker ranker(4.0, 2.5, 1.0);

```

**2. Lọc và xếp hạng Top-K tài liệu** từ danh sách ứng viên `CandidatePosting`:

```cpp
std::vector<ScoredDoc> top_docs = ranker.selectTopK(candidates, k);

```

* **`candidates`**: Danh sách `std::vector<CandidatePosting>` thu được từ bước tìm kiếm chỉ mục.
* **`k`**: Số lượng kết quả cao điểm nhất muốn lấy (`size_t`).
* **Giá trị trả về**: Danh sách `std::vector<ScoredDoc>` đã được sắp xếp giảm dần theo điểm số (tối đa `k` phần tử).

**3. Tính điểm riêng lẻ cho một ứng viên** (tùy chọn, thường dùng khi debug hoặc kiểm thử):

```cpp
double score = ranker.computeScore(cand);

```

* **`cand`**: Một bản ghi `CandidatePosting` cần tính điểm.
* **Giá trị trả về**: Điểm số dạng `double` tính theo trọng số đã cấu hình.


### Cấu trúc dữ liệu liên quan (`TopKRanker.hpp`)

**1. `FieldMask` (`uint8_t`) — Bitmask đánh dấu trường dữ liệu khớp truy vấn:**
```cpp
enum FieldMask : uint8_t {
    FIELD_NONE  = 0,      // Không khớp trường nào
    FIELD_NAME  = 1 << 0, // Khớp ở full_name (1)
    FIELD_DIAG  = 1 << 1, // Khớp ở diagnosis (2)
    FIELD_NOTES = 1 << 2  // Khớp ở clinical_notes (4)
};

```

**2. `CandidatePosting` — Dữ liệu đầu vào (từ Người 3 truyền sang `TopKRanker`):**

```cpp
CandidatePosting cand;
cand.doc_id   = "21120001"; // ID bệnh nhân
cand.name_tf  = 1;          // Số lần từ khóa xuất hiện trong full_name
cand.diag_tf  = 2;          // Số lần từ khóa xuất hiện trong diagnosis
cand.notes_tf = 0;          // Số lần từ khóa xuất hiện trong clinical_notes
uint8_t mask  = cand.fieldMask(); // Tự động gộp bitmask các trường có tf > 0

```

**3. `ScoredDoc` — Kết quả đầu ra (trả về cho Người 3 & truyền sang `SnippetExtractor`):**

```cpp
// Kết quả trả về từ ranker.selectTopK(candidates, k):
// - top_docs[i].doc_id         : ID bệnh nhân
// - top_docs[i].score          : Điểm xếp hạng tổng hợp (double)
// - top_docs[i].matched_fields : Bitmask các trường khớp (dùng thẳng cho SnippetExtractor::buildSnippet)

```
