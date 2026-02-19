#!/bin/bash
# =========================================
# SP2025 HW2 自動批改腳本 (需帶參數 WHY)
# =========================================

EXEC="./monarch"
ARG="WHY"
TC_ROOT="testcases/public-testcases"

echo "[BUILD] make"
make >/dev/null 2>&1 || { echo "[ERROR] Build failed"; exit 1; }

if [ ! -x "$EXEC" ]; then
    echo "[ERROR] 找不到執行檔 $EXEC"
    exit 1
fi

for suite_dir in "$TC_ROOT"/public-testcase-*; do
    suite=$(basename "$suite_dir" | cut -d'-' -f3)
    for input in "$suite_dir"/public-input-${suite}-*.txt; do
        base=$(basename "$input" .txt)
        output_expected="${suite_dir}/${base/public-input/public-output}.txt"
        output_got="myout-${suite}-${base##*-}.txt"

        # 執行命令時帶參數 WHY
        $EXEC "$ARG" < "$input" > "$output_got"

        # 僅輸出 diff 結果（無差異則無輸出）
        diff "$output_got" "$output_expected"
    done
done

