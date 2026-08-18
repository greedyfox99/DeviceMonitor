# Git Practice

项目只保留 `DeviceMonitor.pro` 作为 Qt 工程入口。构建产物、数据库、日志和 Qt Creator 个人配置已加入 `.gitignore`，不会污染提交记录。

## First Setup

```powershell
git init
git config user.name "Your Name"
git config user.email "you@example.com"
git status
git add .
git commit -m "chore: create OilWatch project baseline"
```

## Recommended Commits

每完成一个可运行的垂直切片就提交一次：

```powershell
git add src/domain src/application tests
git commit -m "feat: add alarm rule engine"

git add src/infrastructure/storage
git commit -m "perf: batch device samples in sqlite"
```

## Daily Inspection

```powershell
git status
git diff
git diff --cached
git log --oneline --decorate -10
```

## Branch Practice

```powershell
git switch -c feat/device-state-machine
git add src/domain src/infrastructure/transport
git commit -m "feat: add device lifecycle state machine"
git switch main
git merge --no-ff feat/device-state-machine
```

## Recovery Practice

```powershell
git restore --staged path/to/file.cpp
git restore path/to/file.cpp
git revert <commit-id>
```

先用 `git diff` 看清楚改了什么，再执行 `restore` 或 `revert`。不要把 `debug`、`release`、SQLite 数据库和日志提交进仓库。
