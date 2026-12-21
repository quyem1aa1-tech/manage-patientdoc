import ctypes
import os
from pathlib import Path
import re
import sys
import termios
import time
import tty

VALID_COUNT = 100000
GARBAGE_COUNT = 10000

FIRST_NAMES = ["Nguyen", "Tran", "Le", "Pham", "Hoang", "Huynh", "Phan", "Vu", "Vo", "Dang"]
MIDDLE_NAMES = ["Van", "Thi", "Minh", "Hoang", "Quoc", "Thanh", "Duc", "Ngoc", "Gia", "Anh"]
LAST_NAMES = ["Tam", "An", "Binh", "Khoa", "Lan", "Long", "Mai", "Nam", "Phuc", "Vy"]
DIAGNOSES = [
    "viem gan man tinh",
    "tang huyet ap giai doan 1",
    "dai thao duong type 2",
    "viem phe quan cap",
    "roi loan nhip tim",
    "viem da day ta trang",
    "hen phe quan",
    "suy than man",
]
NOTES = [
    "tai kham sau 2 tuan",
    "xet nghiem mau dinh ky",
    "theo doi huyet ap hang ngay",
    "can giam an man va nghi ngoi",
    "cho ket qua sieu am bung",
    "dung thuoc dung lieu chi dinh",
]

CTRL_Q = "\x11"
ANSI_RE = re.compile(r"\x1b\[[0-9;]*m")


class CancelAction(Exception):
    """Raised when user presses Ctrl+Q to cancel and return to the menu."""


def strip_ansi(text: str) -> str:
    return ANSI_RE.sub("", text).strip()


def is_valid_diag_text(text: str) -> bool:
    plain = strip_ansi(text).replace("[", "").replace("]", "").strip()
    if not plain or plain.isdigit():
        return False
    if plain.upper() in {"NOTES", "DIAG", "NAME", "NONE"}:
        return False
    return True


def extract_parts_from_snippet(snippet: str) -> tuple[str, str, str]:
    raw = snippet.strip()
    if "|" not in raw:
        return "", "", raw

    parts = [p.strip() for p in raw.split("|")]
    if len(parts) >= 3:
        return parts[0], parts[1], "|".join(parts[2:])
    if len(parts) == 2:
        return "", parts[0], parts[1]
    return "", "", raw


def sanitize_name(value: str, fallback: str = "-") -> str:
    plain = strip_ansi(value)
    if not plain or plain.isdigit() or plain.upper() in {"NOTES", "DIAG", "NAME", "NONE"}:
        return fallback
    return value.strip()


def sanitize_age(age_raw: str, fallback_age: str) -> str:
    plain = strip_ansi(age_raw)
    if plain.isdigit():
        return age_raw.strip()
    if fallback_age.isdigit():
        return fallback_age
    return "-"


def sanitize_diag(diag_raw: str, snippet_diag: str, age_text: str, fallback_diag: str) -> str:
    age_plain = strip_ansi(age_text)
    for candidate in (diag_raw, snippet_diag, fallback_diag):
        if not candidate:
            continue
        cleaned = candidate.strip()
        if strip_ansi(cleaned) == age_plain:
            continue
        if is_valid_diag_text(cleaned):
            return cleaned
    return fallback_diag if is_valid_diag_text(fallback_diag) else "-"


def sanitize_note(note_raw: str, fallback_note: str) -> str:
    if strip_ansi(note_raw):
        return note_raw.strip()
    if strip_ansi(fallback_note):
        return fallback_note.strip()
    return "-"


def sanitize_snippet(snippet: str, hi_diag: str) -> str:
    _, _, hi_part = extract_parts_from_snippet(snippet)
    cleaned = hi_part.strip() if hi_part.strip() else snippet.strip()
    if not cleaned:
        cleaned = hi_diag
    return cleaned


def read_line_ctrl_q(prompt: str) -> str:
    """Read input line while allowing instant cancellation via Ctrl+Q without pressing Enter."""
    sys.stdout.write(prompt)
    sys.stdout.flush()

    if not sys.stdin.isatty():
        val = input().strip()
        if CTRL_Q in val:
            raise CancelAction()
        return val

    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)
    buf: list[str] = []

    try:
        new_settings = termios.tcgetattr(fd)
        new_settings[0] = new_settings[0] & ~termios.IXON
        new_settings[3] = new_settings[3] & ~termios.ICANON & ~termios.ECHO
        termios.tcsetattr(fd, termios.TCSADRAIN, new_settings)
        tty.setcbreak(fd)

        while True:
            ch = sys.stdin.read(1)
            if not ch:
                continue
            if ch == CTRL_Q:
                sys.stdout.write("\n")
                sys.stdout.flush()
                raise CancelAction()
            if ch in ("\r", "\n"):
                sys.stdout.write("\n")
                sys.stdout.flush()
                return "".join(buf).strip()
            if ch in ("\x7f", "\b"):
                if buf:
                    buf.pop()
                    sys.stdout.write("\b \b")
                    sys.stdout.flush()
            elif ch == "\x03":
                sys.stdout.write("\n")
                sys.stdout.flush()
                raise KeyboardInterrupt()
            elif ch >= " ":
                buf.append(ch)
                sys.stdout.write(ch)
                sys.stdout.flush()
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)


def wait_enter(message: str = "Press Enter to continue (Ctrl+Q to menu)...") -> None:
    read_line_ctrl_q(f"\n[{message}] ")


def prompt_or_cancel(label: str) -> str:
    return read_line_ctrl_q(f" > {label} [Ctrl+Q: menu]: ")


def load_bridge(so_path: Path) -> ctypes.CDLL:
    if not so_path.exists():
        print(f"[ERROR] Could not find {so_path}. Please compile scripts/libpatient_bridge.so first.")
        sys.exit(1)

    lib = ctypes.CDLL(str(so_path))

    lib.bridge_create_engine.argtypes = []
    lib.bridge_create_engine.restype = ctypes.c_void_p

    lib.bridge_destroy_engine.argtypes = [ctypes.c_void_p]
    lib.bridge_destroy_engine.restype = None

    lib.bridge_free_string.argtypes = [ctypes.c_void_p]
    lib.bridge_free_string.restype = None

    lib.bridge_doc_count.argtypes = [ctypes.c_void_p]
    lib.bridge_doc_count.restype = ctypes.c_size_t

    lib.bridge_vocab_token_count.argtypes = [ctypes.c_void_p]
    lib.bridge_vocab_token_count.restype = ctypes.c_size_t

    lib.bridge_last_crud_ms.argtypes = [ctypes.c_void_p]
    lib.bridge_last_crud_ms.restype = ctypes.c_double

    lib.bridge_add_doc.argtypes = [
        ctypes.c_void_p,
        ctypes.c_char_p,
        ctypes.c_char_p,
        ctypes.c_int,
        ctypes.c_char_p,
        ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_char_p),
    ]
    lib.bridge_add_doc.restype = ctypes.c_int

    lib.bridge_update_doc.argtypes = [
        ctypes.c_void_p,
        ctypes.c_char_p,
        ctypes.c_char_p,
        ctypes.c_int,
        ctypes.c_char_p,
        ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_char_p),
    ]
    lib.bridge_update_doc.restype = ctypes.c_int

    lib.bridge_delete_doc.argtypes = [
        ctypes.c_void_p,
        ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_char_p),
    ]
    lib.bridge_delete_doc.restype = ctypes.c_int

    lib.bridge_search_topk.argtypes = [
        ctypes.c_void_p,
        ctypes.c_char_p,
        ctypes.c_size_t,
    ]
    lib.bridge_search_topk.restype = ctypes.c_void_p

    return lib


def consume_c_str(lib: ctypes.CDLL, ptr_val: int | None) -> str:
    if not ptr_val:
        return ""
    raw = ctypes.c_char_p(ptr_val).value
    text = raw.decode("utf-8", errors="replace") if raw else ""
    lib.bridge_free_string(ptr_val)
    return text


def generate_110k_with_garbage(
    data_file: Path,
    valid_count: int = VALID_COUNT,
    garbage_count: int = GARBAGE_COUNT,
) -> None:
    data_file.parent.mkdir(parents=True, exist_ok=True)
    lines: list[str] = []

    for i in range(1, valid_count + 1):
        year = 2020 + (i % 7)
        pid = f"IUP-{i:06d}-{year:04d}"
        full_name = (
            f"{FIRST_NAMES[i % 10]} "
            f"{MIDDLE_NAMES[(i // 10) % 10]} "
            f"{LAST_NAMES[(i // 100) % 10]}"
        )
        age = 18 + (i % 65)
        diag = DIAGNOSES[i % 8]
        note = NOTES[i % 6]
        lines.append(f"{pid}\t{full_name}\t{age}\t{diag}\t{note}\n")

    for j in range(1, garbage_count + 1):
        idx = valid_count + j
        year = 2020 + (idx % 7)
        pid = f"IUP-{idx:06d}-{year:04d}"
        mode = j % 3
        if mode == 0:
            lines.append(f"INVALID-{idx}\tNguyen Van 99\t250\tgarbage diag\tgarbage note\n")
        elif mode == 1:
            lines.append(f"{pid}\tTran Thi 123\t-5\tunknown diag\tinvalid age\n")
        else:
            lines.append(f"BADID-{idx}\tLe Minh @#\t999\tcorrupt record\tcheck log\n")

    data_file.write_text("".join(lines), encoding="utf-8")


def load_records_from_file(
    lib: ctypes.CDLL, engine: int, data_file: Path
) -> tuple[int, dict[str, tuple[str, int, str, str]]]:
    records: dict[str, tuple[str, int, str, str]] = {}
    loaded = 0
    for line in data_file.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        parts = line.split("\t")
        if len(parts) != 5:
            continue
        pid, name, age_s, diag, note = parts
        try:
            age = int(age_s)
        except ValueError:
            continue
        err_ptr = ctypes.c_char_p(None)
        ok = lib.bridge_add_doc(
            engine,
            pid.encode("utf-8"),
            name.encode("utf-8"),
            age,
            diag.encode("utf-8"),
            note.encode("utf-8"),
            ctypes.byref(err_ptr),
        )
        consume_c_str(lib, ctypes.cast(err_ptr, ctypes.c_void_p).value)
        if ok:
            records[pid] = (name, age, diag, note)
            loaded += 1
    return loaded, records


def save_records_to_file(
    data_file: Path, records: dict[str, tuple[str, int, str, str]]
) -> float:
    t0 = time.perf_counter()
    data_file.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        f"{pid}\t{vals[0]}\t{vals[1]}\t{vals[2]}\t{vals[3]}\n"
        for pid, vals in sorted(records.items())
    ]
    data_file.write_text("".join(lines), encoding="utf-8")
    return (time.perf_counter() - t0) * 1000.0


def print_banner() -> None:
    print("=" * 80)
    print("   PATIENT SEARCH & SYNC STORAGE CLI (110,000 RECORDS + LIVE CRUD)")
    print("=" * 80)


def print_timing_for_mode(
    mode: str,
    bulk_ms: float,
    crud_ms: float = 0.0,
    file_io_ms: float = 0.0,
    search_timings: tuple[float, float, float, float, float, float] = (0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
) -> None:
    print("-" * 80)
    print(" PART 3: EXECUTION TIME (ms)")
    print("-" * 80)
    if mode == "1":
        print(f" Add (1 record)   : {crud_ms:10.4f} ms")
        if file_io_ms > 0.0:
            print(f" File sync        : {file_io_ms:10.4f} ms")
        print(f" Bulk load time   : {bulk_ms:10.4f} ms")
    elif mode == "2":
        print(f" Update (1 record): {crud_ms:10.4f} ms")
        if file_io_ms > 0.0:
            print(f" File sync        : {file_io_ms:10.4f} ms")
        print(f" Bulk load time   : {bulk_ms:10.4f} ms")
    elif mode == "3":
        print(f" Delete (1 record): {crud_ms:10.4f} ms")
        if file_io_ms > 0.0:
            print(f" File sync        : {file_io_ms:10.4f} ms")
        print(f" Bulk load time   : {bulk_ms:10.4f} ms")
    elif mode == "4":
        _, s1, s2, s3, s4, total_ms = search_timings
        print(f" [1] Trie/Query   : {s1:10.4f} ms")
        print(f" [2] Galloping/ID : {s2:10.4f} ms")
        print(f" [3] TF/Highlight : {s3:10.4f} ms")
        print(f" [4] TopK/Snippet : {s4:10.4f} ms")
        print(f" Total Search     : {total_ms:10.4f} ms")
        print(f" Bulk load time   : {bulk_ms:10.4f} ms")
    else:
        print(f" Bulk load time   : {bulk_ms:10.4f} ms")


def parse_search_payload(payload: str) -> dict:
    tokens: list[str] = []
    total_matches = 0
    items: list[dict] = []
    timings = (0.0, 0.0, 0.0, 0.0, 0.0, 0.0)

    for line in payload.splitlines():
        if line.startswith("TOKENS|"):
            raw_toks = line[len("TOKENS|"):]
            tokens = [t.strip() for t in raw_toks.split(",") if t.strip()]
        elif line.startswith("TOTAL|"):
            try:
                total_matches = int(line[len("TOTAL|"):].strip())
            except ValueError:
                total_matches = 0
        elif line.startswith("ITEM|"):
            # Định dạng 9 cột (sau "ITEM|" là 8 phần tử):
            # doc_id|score|mask|hi_age|hi_name|hi_diag|hi_snippet|hi_note
            parts = line[len("ITEM|"):].split("|")
            if len(parts) >= 8:
                try:
                    score_val = float(parts[1])
                except ValueError:
                    score_val = 0.0
                items.append({
                    "doc_id": parts[0].strip(),
                    "score": score_val,
                    "mask": parts[2].strip(),
                    "age": parts[3].strip(),
                    "hi_name": parts[4].strip(),
                    "hi_diag": parts[5].strip(),
                    "snippet": "|".join(parts[6:-1]).strip(),
                    "hi_note": parts[-1].strip(),
                })
            elif len(parts) >= 7:
                try:
                    score_val = float(parts[1])
                except ValueError:
                    score_val = 0.0
                items.append({
                    "doc_id": parts[0].strip(),
                    "score": score_val,
                    "mask": parts[2].strip(),
                    "age": parts[3].strip(),
                    "hi_name": parts[4].strip(),
                    "hi_diag": parts[5].strip(),
                    "snippet": "|".join(parts[6:]).strip(),
                    "hi_note": "",
                })
        elif line.startswith("TIMING|"):
            t_parts = line[len("TIMING|"):].split("|")
            if len(t_parts) == 6:
                try:
                    timings = tuple(float(x) for x in t_parts)
                except ValueError:
                    timings = (0.0, 0.0, 0.0, 0.0, 0.0, 0.0)

    return {
        "tokens": tokens,
        "total": total_matches,
        "items": items,
        "timings": timings,
    }


def main() -> None:
    repo_root = Path(__file__).resolve().parent.parent
    so_path = Path(__file__).resolve().parent / "libpatient_bridge.so"
    env_data = os.environ.get("PATIENT_DATA_FILE", "").strip()
    data_file = Path(env_data) if env_data else (repo_root / "data" / "patients_110k.txt")

    lib = load_bridge(so_path)
    engine = lib.bridge_create_engine()
    sync_file_on_crud = True

    try:
        print_banner()
        t_init_start = time.perf_counter()
        if not data_file.exists():
            generate_110k_with_garbage(data_file, VALID_COUNT, GARBAGE_COUNT)
        loaded_count, records = load_records_from_file(lib, engine, data_file)
        bulk_ms = (time.perf_counter() - t_init_start) * 1000.0
        vocab_cnt = lib.bridge_vocab_token_count(engine)

        print(f"[INIT] Data file: {data_file.relative_to(repo_root)} ({loaded_count:,} valid records loaded)")
        print(f"       Unique tokens: {vocab_cnt:,} | Bulk load time: {bulk_ms:.4f} ms")

        while True:
            cur_docs = lib.bridge_doc_count(engine)
            sync_label = (
                f"ON (write to {data_file.relative_to(repo_root)})"
                if sync_file_on_crud
                else "OFF (in-memory only)"
            )
            print("-" * 80)
            print(f" PART 1: INPUT (DATA ENTRY & KEYBOARD ACTIONS)  [Records: {cur_docs:,}]")
            print("-" * 80)
            print(f" Current CRUD file sync mode: {sync_label}")
            print("   [1] Add new record    -> Enter ID (IUP-XXXXXX-YYYY), Name, Age, Diagnosis, Note")
            print("   [2] Update record     -> Edit directly on initial records or newly added records")
            print("   [3] Delete record     -> Remove from InvertedIndex & prune dead tokens in TermTrie")
            print("   [4] Search            -> Enter query (comma-separated ',' OR space-separated)")
            print(f"   [5] Toggle CRUD file sync to {data_file.relative_to(repo_root)}")
            print("   [0] Exit program")
            print("   * Note: Press Ctrl+Q at any prompt to cancel and return to the menu.")

            choice = read_line_ctrl_q("\n > Enter choice: ")

            if choice == "0":
                print("Exited program.")
                break

            try:
                if choice in ("1", "2", "3", "4", "5"):
                    wait_enter("Press Enter to open input")

                if choice == "5":
                    sync_file_on_crud = not sync_file_on_crud
                    wait_enter("Press Enter to show output")
                    print("-" * 80)
                    print(" PART 2: OUTPUT (WEIGHTED TOP-K & SNIPPET)")
                    print("-" * 80)
                    print(f" Switched CRUD file sync mode to: {'ON' if sync_file_on_crud else 'OFF'}")
                    wait_enter("Press Enter to show time")
                    print_timing_for_mode("5", bulk_ms)
                    wait_enter("Press Enter to return to menu")

                elif choice in ("1", "2"):
                    action_label = "ADD" if choice == "1" else "UPDATE"
                    pid = prompt_or_cancel("Enter ID (e.g. IUP-200001-2026)")
                    name = prompt_or_cancel("Enter Full Name (e.g. Nguyen Van An)")
                    age_raw = prompt_or_cancel("Enter Age (0..149)")
                    diag = prompt_or_cancel("Enter Diagnosis")
                    note = prompt_or_cancel("Enter Note")

                    wait_enter("Press Enter to show output")

                    try:
                        age_val = int(age_raw)
                    except ValueError:
                        print("-" * 80)
                        print(" PART 2: OUTPUT (WEIGHTED TOP-K & SNIPPET)")
                        print("-" * 80)
                        print(f" [{action_label}] FAILED: Age '{age_raw}' is not a valid integer.")
                        wait_enter("Press Enter to show time")
                        print_timing_for_mode(choice, bulk_ms, lib.bridge_last_crud_ms(engine), 0.0)
                        wait_enter("Press Enter to return to menu")
                        continue

                    out_msg = ctypes.c_char_p(None)
                    if choice == "1":
                        ok = lib.bridge_add_doc(
                            engine,
                            pid.encode("utf-8"),
                            name.encode("utf-8"),
                            age_val,
                            diag.encode("utf-8"),
                            note.encode("utf-8"),
                            ctypes.byref(out_msg),
                        )
                    else:
                        ok = lib.bridge_update_doc(
                            engine,
                            pid.encode("utf-8"),
                            name.encode("utf-8"),
                            age_val,
                            diag.encode("utf-8"),
                            note.encode("utf-8"),
                            ctypes.byref(out_msg),
                        )

                    msg_text = consume_c_str(lib, ctypes.cast(out_msg, ctypes.c_void_p).value)
                    file_io_ms = 0.0
                    if ok:
                        records[pid] = (name, age_val, diag, note)
                        if sync_file_on_crud:
                            file_io_ms = save_records_to_file(data_file, records)

                    status_str = "SUCCESS" if ok else "FAILED"
                    print("-" * 80)
                    print(" PART 2: OUTPUT (WEIGHTED TOP-K & SNIPPET)")
                    print("-" * 80)
                    print(
                        f" [{action_label}] {status_str}: {msg_text} | "
                        f"Current total records: {lib.bridge_doc_count(engine):,}"
                    )
                    wait_enter("Press Enter to show time")
                    print_timing_for_mode(choice, bulk_ms, lib.bridge_last_crud_ms(engine), file_io_ms)
                    wait_enter("Press Enter to return to menu")

                elif choice == "3":
                    pid = prompt_or_cancel("Enter ID to delete (e.g. IUP-000001-2021)")
                    wait_enter("Press Enter to show output")

                    out_msg = ctypes.c_char_p(None)
                    ok = lib.bridge_delete_doc(
                        engine,
                        pid.encode("utf-8"),
                        ctypes.byref(out_msg),
                    )
                    msg_text = consume_c_str(lib, ctypes.cast(out_msg, ctypes.c_void_p).value)
                    file_io_ms = 0.0
                    if ok:
                        records.pop(pid, None)
                        if sync_file_on_crud:
                            file_io_ms = save_records_to_file(data_file, records)

                    status_str = "SUCCESS" if ok else "FAILED"
                    print("-" * 80)
                    print(" PART 2: OUTPUT (WEIGHTED TOP-K & SNIPPET)")
                    print("-" * 80)
                    print(
                        f" [DELETE] {status_str}: {msg_text} | "
                        f"Current total records: {lib.bridge_doc_count(engine):,}"
                    )
                    wait_enter("Press Enter to show time")
                    print_timing_for_mode("3", bulk_ms, lib.bridge_last_crud_ms(engine), file_io_ms)
                    wait_enter("Press Enter to return to menu")

                elif choice == "4":
                    query = prompt_or_cancel("Enter search keywords")
                    topk_raw = prompt_or_cancel("Enter Top-K to display (default 5)")

                    wait_enter("Press Enter to show output")

                    try:
                        top_k = int(topk_raw) if topk_raw else 5
                        if top_k <= 0:
                            top_k = 5
                    except ValueError:
                        top_k = 5

                    raw_ptr = lib.bridge_search_topk(engine, query.encode("utf-8"), top_k)
                    payload = consume_c_str(lib, raw_ptr)
                    parsed = parse_search_payload(payload)

                    print("-" * 80)
                    print(" PART 2: OUTPUT (WEIGHTED TOP-K & SNIPPET)")
                    print("-" * 80)
                    print(f" Normalized query: {parsed['tokens']} | Total matched records: {parsed['total']:,}")
                    print(f" Displaying Top-{top_k} highest-scoring results:\n")

                    if not parsed["items"]:
                        print("   (No matching records found for this query.)")
                    else:
                        for rank_idx, item in enumerate(parsed["items"], start=1):
                            doc_id = item["doc_id"]
                            cached = records.get(doc_id)
                            fallback_name = cached[0] if cached else "-"
                            fallback_age = str(cached[1]) if cached else "-"
                            fallback_diag = cached[2] if cached else "-"
                            fallback_note = cached[3] if cached else "-"

                            snippet_name, snippet_diag, _ = extract_parts_from_snippet(item["snippet"])

                            display_name = sanitize_name(
                                item["hi_name"] if is_valid_diag_text(item["hi_name"]) else snippet_name,
                                fallback_name,
                            )
                            display_age = sanitize_age(item["age"], fallback_age)
                            display_diag = sanitize_diag(
                                item["hi_diag"], snippet_diag, display_age, fallback_diag
                            )
                            display_note = sanitize_note(item.get("hi_note", ""), fallback_note)
                            display_snippet = sanitize_snippet(item["snippet"], display_diag)

                            print(
                                f"   [TopK #{rank_idx}] ID: {doc_id} | "
                                f"Score: {item['score']:.2f} | FieldMask: {item['mask']}"
                            )
                            print(f"             Name      : {display_name}")
                            print(f"             Age       : {display_age}")
                            print(f"             Diagnosis : {display_diag}")
                            print(f"             Note      : {display_note}")
                            print(f"             Snippet   : {display_snippet}\n")

                    print_timing_for_mode("4", bulk_ms, search_timings=parsed["timings"])
                    wait_enter("Press Enter to return to menu")

                else:
                    print("Invalid choice, please enter a number from 0 to 5.")

            except CancelAction:
                print("\n[INFO] Action cancelled, returning to menu.")

    finally:
        lib.bridge_destroy_engine(engine)


if __name__ == "__main__":
    main()