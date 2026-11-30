### `SnippetExtractor` — Hướng dẫn sử dụng nhanh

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

