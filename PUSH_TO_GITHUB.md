# instar 开源发布 —— 剩余操作清单

本地仓库已准备完毕，剩余步骤需要你在 GitHub 网页端操作一次，然后在本地执行推送命令。

## 当前状态（已完成）

- 源码目录已初始化 Git 仓库（分支 `main`），首次提交：`2451b14`
- 已排除：`.jys` / `.jhd` 出生档案、build 目录、dist 打包目录、开发截图、第三方压缩包
- 已新增：`LICENSE`（AGPL-3.0）、`README.md`、`.gitignore`、`RELEASE_MANIFEST.md`
- 版本标签：`v0.6.1` → 指向源码提交 `8117008`，与便携版成品一一对应
- 便携版成品已打包：`dist/instar-win64-v0.6.1-portable.zip`（33.2 MB，SHA-256 `3b9eb49e…`）
- 提交身份：Yixue <yixue@users.noreply.github.com>（仅本仓库，可随时修改）

## 源码与成品的对应关系（已核验）

- 成品主程序 `instar.exe` 的 SHA-256：`d23c6c54…`，由当前源码直接编译（构建产物与 dist 成品 MD5 均为 `802abb54…`）。
- 与源码提交 `8117008` 一一对应，详见 `RELEASE_MANIFEST.md`。
- 昨天 20:19 的旧成品（`7df1c14e…`）功能等价，但其源码文本已被重构覆盖，不作为发布版本。

## 待办 1：在 GitHub 创建公开仓库

1. 打开 https://github.com/new 并登录。
2. Repository name 填：`instar`（或你喜欢的名字，如 `instar-jyotish`）。
3. Description（可选）：`吠陀占星工作台 · A Vedic Astrology Workbench in C++/Qt`。
4. 选择 **Public**（公开）。
5. **不要勾选** "Add a README file"、".gitignore"、"Choose a license" —— 本地已有这些文件，勾选会造成冲突。
6. 点击 **Create repository**。

## 待办 2：本地推送

在 `C:/Users/gaohong/WorkBuddy/2026-12-11-17-41-03/jyotish-studio` 目录执行（把 `你的用户名` 替换为你的 GitHub 用户名）：

```bash
git remote add origin https://github.com/你的用户名/instar.git
git push -u origin main
```

首次推送会弹出 GitHub 登录授权窗口：选择 "Sign in with your browser" → 浏览器里点 "Authorize git-ecosystem" 即可。

如果提示 remote 已存在，用 `git remote set-url origin https://github.com/你的用户名/instar.git` 替换。

## 待办 3：发布后检查

- 打开仓库页面，确认 README 正常显示、LICENSE 被识别为 AGPL-3.0。
- 检查仓库里**没有**任何 `.jys` / `.jhd` 文件或包含真实出生信息的截图。
- 在 About 栏补上许可证描述与 Topics（如 `jyotish`、`vedic-astrology`、`qt`、`cpp`）。
- 推送标签：`git push origin v0.6.1`（让 GitHub 上出现版本节点）。
- 创建 Release：Tag 选 `v0.6.1`，标题填 `instar v0.6.1`，说明中引用 `RELEASE_MANIFEST.md` 的哈希值。
- 把 `dist/instar-win64-v0.6.1-portable.zip` 作为附件上传（33.2 MB，GitHub Release 单文件上限 2 GB，可直接传）。这样源码与成品在同一页面，下载者可凭 SHA-256 校验。

## 可选：修改提交身份

如需改名或换邮箱（仅影响本仓库后续提交）：

```bash
git config user.name "你的名字"
git config user.email "你的邮箱@example.com"
git commit --amend --reset-author --no-edit
git push --force-with-lease origin main
```

注意：仅在首次推送前执行 `--amend` 最安全；已推送后可改用上面的 `--force-with-lease`，但协作者需要重新克隆。
