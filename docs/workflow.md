# Quick Start Guide

Welcome to the project! Follow these simple steps to set up your environment and start coding.

---

### Step 1: Install Required Tools (Linux / Ubuntu)

Open your terminal and run this command once to install the core build tools:

```bash
sudo apt update && sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    clang-format \
    clang-tidy \
    clangd \
    shellcheck
```

### Step 2: Open and Explore

**1. Clone the repository and open it in VS Code:**

```bash
git clone <repo-url>
cd <repo-name>
code .
```

**2. Open the terminal inside VS Code and simply type:**
```bash
make
```

---