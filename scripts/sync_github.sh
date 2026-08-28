#!/usr/bin/env bash
#
# 与 GitHub 同步当前源码（默认分支 li）。
# 只推送当前提交里的文件树，不会上传本地旧历史中的 data/ 数据包。
# 若当前树包含 data/、build/、install/、log/（除 data/.gitkeep）或单文件超过 90MB，则拒绝推送。
#
# 用法:
#   ./scripts/sync_github.sh           # 推送到 github/li
#   ./scripts/sync_github.sh push
#   ./scripts/sync_github.sh pull      # 从 github/li 快进拉取
#

set -euo pipefail

REMOTE="${GITHUB_REMOTE:-github}"
BRANCH="${GITHUB_BRANCH:-li}"
MAX_BYTES="$((90 * 1024 * 1024))"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "$REPO_ROOT"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

log_info()  { echo -e "${GREEN}[INFO]${NC}  $*"; }
log_warn()  { echo -e "${YELLOW}[WARN]${NC}  $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }

ensure_remote() {
    if ! git remote get-url "$REMOTE" >/dev/null 2>&1; then
        git remote add "$REMOTE" git@github.com:LiHongyu0510/perception_tools.git
        log_info "已添加远程 ${REMOTE}"
    fi
}

forbidden_paths_in_head() {
    git ls-tree -r --name-only HEAD | awk '
        $0 == "data/.gitkeep" { next }
        $0 ~ /^(data|build|install|log)\// { print }
    '
}

oversized_blobs_in_head() {
    git ls-tree -r -l HEAD | awk -v max="$MAX_BYTES" '
        $4 == "data/.gitkeep" { next }
        $2 == "blob" && $4+0 > max {
            printf "%s\t%s\n", $4, $5
        }
    '
}

ensure_clean_source_tree() {
    local bad oversized
    bad="$(forbidden_paths_in_head || true)"
    if [[ -n "$bad" ]]; then
        log_error "当前提交包含不应上传的路径（data/ 或编译产物）:"
        echo "$bad"
        exit 1
    fi
    oversized="$(oversized_blobs_in_head || true)"
    if [[ -n "$oversized" ]]; then
        log_error "当前提交包含超过 90MB 的文件，GitHub 会拒绝:"
        echo "$oversized"
        exit 1
    fi
}

cmd_pull() {
    ensure_remote
    git fetch "$REMOTE"
    git pull --ff-only "$REMOTE" "$BRANCH"
    git branch --set-upstream-to="${REMOTE}/${BRANCH}" >/dev/null 2>&1 || true
    log_info "已从 ${REMOTE}/${BRANCH} 快进更新"
}

cmd_push() {
    ensure_remote
    if [[ -n "$(git status --porcelain)" ]]; then
        log_error "工作区有未提交改动，请先 commit 再同步"
        git status -sb
        exit 1
    fi

    ensure_clean_source_tree
    git fetch "$REMOTE"

    local local_head remote_head tree msg new_commit
    local_head="$(git rev-parse HEAD)"
    if git rev-parse --verify "${REMOTE}/${BRANCH}" >/dev/null 2>&1; then
        remote_head="$(git rev-parse "${REMOTE}/${BRANCH}")"
    else
        remote_head=""
    fi

    if [[ -n "$remote_head" && "$local_head" == "$remote_head" ]]; then
        log_info "已与 ${REMOTE}/${BRANCH} 一致，无需推送"
        git branch --set-upstream-to="${REMOTE}/${BRANCH}" >/dev/null 2>&1 || true
        return 0
    fi

    # 本地已是 GitHub 历史的后续提交：直接推送，保留真实 commit
    if [[ -n "$remote_head" ]] && git merge-base --is-ancestor "$remote_head" "$local_head"; then
        git push -u "$REMOTE" "HEAD:${BRANCH}"
        log_info "已推送到 ${REMOTE}/${BRANCH}"
        return 0
    fi

    # 历史分叉或不相关（本地仍带着旧数据包历史）：只把当前文件树接到 GitHub 上
    if [[ -z "$remote_head" ]]; then
        log_warn "远程尚无 ${BRANCH}，推送当前提交"
        git push -u "$REMOTE" "HEAD:${BRANCH}"
        log_info "已推送到 ${REMOTE}/${BRANCH}"
        return 0
    fi

    log_warn "本地与 GitHub 历史不一致，按当前文件树接到 ${REMOTE}/${BRANCH}（不上传本地旧数据包）"
    tree="$(git rev-parse HEAD^{tree})"
    msg="$(git log -1 --format=%B)"
    new_commit="$(git commit-tree "$tree" -p "$remote_head" -m "$msg")"
    git push -u "$REMOTE" "${new_commit}:${BRANCH}"
    git reset --hard "$new_commit"
    log_info "已推送到 ${REMOTE}/${BRANCH}，本地 ${BRANCH} 已对齐 GitHub"
}

usage() {
    sed -n '2,12p' "$0" | sed 's/^# \?//'
}

case "${1:-push}" in
    push) cmd_push ;;
    pull) cmd_pull ;;
    -h|--help|help) usage ;;
    *)
        log_error "未知参数: $1"
        usage
        exit 1
        ;;
esac
