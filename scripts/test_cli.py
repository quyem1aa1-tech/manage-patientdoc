import ctypes
from pathlib import Path
import sys
import termios
import time
import tty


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


class CancelAction(Exception):
    """Raised when user presses Ctrl+Q to cancel and return to the menu."""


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


def generate_10k_file(data_file: Path, count: int = 10000) -> None:
    data_file.parent.mkdir(parents=True, exist_ok=True)
    lines: list[str] = []
    for i in range(1, count + 1):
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
    print("   PATIENT SEARCH & SYNC STORAGE CLI (10,000 RECORDS + LIVE CRUD)")
    print("=" * 80)


def print_timing_for_mode(
    mode: str,
    bulk_10k_ms: float,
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
        print(f" Add (10k bulk)   : {bulk_10k_ms:10.4f} ms")
    elif mode == "2":
        print(f" Update (1 record): {crud_ms:10.4f} ms")
        if file_io_ms > 0.0:
            print(f" File sync        : {file_io_ms:10.4f} ms")
        print(f" Add (10k bulk)   : {bulk_10k_ms:10.4f} ms")
    elif mode == "3":
        print(f" Delete (1 record): {crud_ms:10.4f} ms")
        if file_io_ms > 0.0:
            print(f" File sync        : {file_io_ms:10.4f} ms")
        print(f" Add (10k bulk)   : {bulk_10k_ms:10.4f} ms")
    elif mode == "4":
        _, s1, s2, s3, s4, total_ms = search_timings
        print(f" [1] Trie/Query   : {s1:10.4f} ms")
        print(f" [2] Galloping/ID : {s2:10.4f} ms")
        print(f" [3] TF/Highlight : {s3:10.4f} ms")
        print(f" [4] TopK/Snippet : {s4:10.4f} ms")
        print(f" Total Search     : {total_ms:10.4f} ms")
        print(f" Add (10k bulk)   : {bulk_10k_ms:10.4f} ms")
    else:
        print(f" Add (10k bulk)   : {bulk_10k_ms:10.4f} ms")


def parse_search_payload(payload: str) -> dict:
    tokens: list[str] = []
    total_matches = 0
    items: list[dict] = []
    timings = (0.0, 0.0, 0.0, 0.0, 0.0, 0.0)

    for line in payload.splitlines():
        if line.startswith("TOKENS|"):
            raw_toks = line[len("TOKENS|"):]
            tokens = [t for t in raw_toks.split(",") if t]
        elif line.startswith("TOTAL|"):
            total_matches = int(line[len("TOTAL|"):])
        elif line.startswith("ITEM|"):
            parts = line[len("ITEM|"):].split("|", maxsplit=7)
            if len(parts) == 8:
                items.append({
                    "doc_id": parts[0],
                    "score": float(parts[1]),
                    "mask": parts[2],
                    "age": parts[3],
                    "hi_name": parts[4],
                    "hi_diag": parts[5],
                    "snippet": parts[7],
                })
        elif line.startswith("TIMING|"):
            t_parts = line[len("TIMING|"):].split("|")
            if len(t_parts) == 6:
                timings = tuple(float(x) for x in t_parts)

    return {
        "tokens": tokens,
        "total": total_matches,
        "items": items,
        "timings": timings,
    }


def main() -> None:
    repo_root = Path(__file__).resolve().parent.parent
    so_path = Path(__file__).resolve().parent / "libpatient_bridge.so"
    data_file = repo_root / "tests" / "data" / "patients_10k.txt"

    lib = load_bridge(so_path)
    engine = lib.bridge_create_engine()
    sync_file_on_crud = True

    try:
        print_banner()
        t_init_start = time.perf_counter()
        if not data_file.exists():
            generate_10k_file(data_file, 10000)
        loaded_count, records = load_records_from_file(lib, engine, data_file)
        bulk_10k_ms = (time.perf_counter() - t_init_start) * 1000.0
        vocab_cnt = lib.bridge_vocab_token_count(engine)

        print(f"[INIT] Data file: {data_file.relative_to(repo_root)} ({loaded_count:,} records)")
        print(f"       Unique tokens: {vocab_cnt:,} | 10k load/add time: {bulk_10k_ms:.4f} ms")

        while True:
            cur_docs = lib.bridge_doc_count(engine)
            sync_label = (
                "ON (write to tests/data/patients_10k.txt)"
                if sync_file_on_crud
                else "OFF (in-memory only)"
            )
            print("-" * 80)
            print(f" PART 1: INPUT (DATA ENTRY & KEYBOARD ACTIONS)  [Records: {cur_docs:,}]")
            print("-" * 80)
            print(f" Current CRUD file sync mode: {sync_label}")
            print("   [1] Add new record    -> Enter ID (IUP-XXXXXX-YYYY), Name, Age, Diagnosis, Note")
            print("   [2] Update record     -> Edit directly on initial 10k records or newly added records")
            print("   [3] Delete record     -> Remove from InvertedIndex & prune dead tokens in TermTrie")
            print("   [4] Search            -> Enter query (comma-separated ',' OR space-separated)")
            print("   [5] Toggle CRUD file sync to tests/data/patients_10k.txt")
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
                    print_timing_for_mode("5", bulk_10k_ms)
                    wait_enter("Press Enter to return to menu")

                elif choice in ("1", "2"):
                    action_label = "ADD" if choice == "1" else "UPDATE"
                    pid = prompt_or_cancel("Enter ID (e.g. IUP-010001-2026)")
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
                        print_timing_for_mode(choice, bulk_10k_ms, lib.bridge_last_crud_ms(engine), 0.0)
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
                    print_timing_for_mode(choice, bulk_10k_ms, lib.bridge_last_crud_ms(engine), file_io_ms)
                    wait_enter("Press Enter to return to menu")

                elif choice == "3":
                    pid = prompt_or_cancel("Enter ID to delete (e.g. IUP-000001-2020)")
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
                    print_timing_for_mode("3", bulk_10k_ms, lib.bridge_last_crud_ms(engine), file_io_ms)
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
                            print(
                                f"   [TopK #{rank_idx}] ID: {item['doc_id']} | "
                                f"Score: {item['score']:.2f} | FieldMask: {item['mask']}"
                            )
                            print(f"             Name   : {item['hi_name']}")
                            print(f"             Age    : {item['age']} | Diagnosis: {item['hi_diag']}")
                            print(f"             Snippet: {item['snippet']}\n")

                    print_timing_for_mode("4", bulk_10k_ms, search_timings=parsed["timings"])
                    wait_enter("Press Enter to return to menu")

                else:
                    print("Invalid choice, please enter a number from 0 to 5.")

            except CancelAction:
                print("\n[INFO] Action cancelled, returning to menu.")

    finally:
        lib.bridge_destroy_engine(engine)


if __name__ == "__main__":
    main()

"""
================================================================================
DETAILED BUILD & TEST GUIDE (WSL UBUNTU)
File: scripts/test_cli.py
================================================================================

1. RELATED FILE STRUCTURE:
   - scripts/bridge_cli.cpp       : C++ bridge (extern "C") calling the 3 core modules
   - scripts/libpatient_bridge.so : Shared library compiled from bridge_cli.cpp
   - scripts/test_cli.py          : 3-part CLI interface (Input - Output - Timing)
   - tests/data/patients_10k.txt  : 10,000-record dataset (id\tname\tage\tdiag\tnote)

2. BUILD & RUN STEPS ON WSL UBUNTU TERMINAL:
   Step 1: Navigate to the project root directory
     cd ~/manage-patientdoc

   Step 2: Configure CMake with -fPIC enabled and build the 3 C++ static libraries
     cmake -S . -B build -G Ninja -DCMAKE_POSITION_INDEPENDENT_CODE=ON
     cmake --build build

   Step 3: Compile scripts/bridge_cli.cpp into scripts/libpatient_bridge.so
     LIB_CHUNG=$(find build -name "libmod_chungchitam.a" | head -n 1)
     LIB_VINH=$(find build -name "libmod_trinhtranvinh.a" | head -n 1)
     LIB_TRUONG=$(find build -name "libmod_truongthevinh.a" | head -n 1)

     g++ -std=c++20 -fPIC -shared scripts/bridge_cli.cpp \
       -Iinclude \
       -Iinternal \
       -Imodules/ChungChiTam \
       -Imodules/TrinhTranVinh \
       -Imodules/TruongTheVinh \
       -Wl,--whole-archive \
         "$LIB_CHUNG" \
         "$LIB_VINH" \
         "$LIB_TRUONG" \
       -Wl,--no-whole-archive \
       -o scripts/libpatient_bridge.so

   Step 4: Run the interactive CLI test program
     python3 scripts/test_cli.py

3. INTERACTIVE MENU TEST SCENARIOS:
   - Select [4] (Search):
     * Space-separated (no comma): viem gan tam      | Top-K: 5
     * Comma-separated & age     : 25, viem phe quan | Top-K: 3
   - Select [1] (Add):
     * ID: IUP-010001-2026 | Name: Chung Chi Tam | Age: 19
     * Diagnosis: viem gan sieu vi | Note: kham lan dau
   - Select [2] (Update): Edit an existing patient record by ID (auto-prunes dead tokens in TermTrie)
   - Select [3] (Delete): Remove a patient record by ID (auto-prunes dead tokens in TermTrie)
   - Select [5] (Toggle): Enable/Disable automatic CRUD persistence to tests/data/patients_10k.txt
   - Enter 'q' or ':q' at any input prompt inside [1..4] to cancel and return to the main menu.
================================================================================
"""

import ctypes
# ... (keep the rest of the code below unchanged)