# 发布流程

本指南面向 RandX 维护者，描述如何将新版本发布到三个发布渠道。

2.0 的类型和状态契约按主版本管理，用户适配步骤见[升级到 2.0](升级到2.0.md)。源码版本、发布归档与上游包仓库各有独立的版本记录。执行顺序见[后续版本发布](#后续版本发布)。

## 共同源码维护与发布检查

维护入口为 `src/header_sources/targets.json` 及其引用的 `.inc` 文件。修改公共定义时编辑 `common/` 来源；修改标准约束、专属能力或适配时编辑对应的 `cpp23/`、`cpp17/` 来源。生产头文件由来源拼装生成，两个版本的来源和受影响产物必须在同一提交中更新。归属与声明上下文见 [共同源码迁移清单](共同源码迁移清单.md)。

在 Miniconda 环境中使用 Python 3.12 或以上版本执行维护检查：

```powershell
python -X utf8 tools/generate_headers.py --write
python -X utf8 -m unittest discover -s tools -p 'test_*header*.py' -v
python -X utf8 tools/generate_headers.py --check
```

单元测试由 `tools/test_generate_headers.py` 和 `tools/test_header_sources.py` 提供，覆盖生成规则、命令行为、逐行映射、两版声明与完整正文的双向定位，以及来源可达性和共同归属。配置中的目标名和输出路径必须唯一；生成器在写入前拒绝重复映射名、规范化后重合或 Windows 大小写冲突的输出路径。`targets.json` 与 `@randx-include` 使用 POSIX 相对路径和 `/` 分隔符，反斜杠会被拒绝；来源映射也使用 POSIX 相对路径，因此在 Windows 和 Linux 上格式一致。

编译诊断继续指向实际消费的 `RandX.hpp` 或 `RandX_Cpp17.hpp` 行号。需要定位维护来源时，执行 `python -X utf8 tools/generate_headers.py --map-dir build/header-maps`；每个目标的 JSON 中，`mappings` 数组记录目标行区间、来源路径和来源行区间。目标行 `L` 对应来源行 `source_start + L - target_start`；按来源路径和来源行筛选全部映射区间，可找到该来源在两个目标中的每次展开位置。临时生成产物可写到 `python -X utf8 tools/generate_headers.py --output-dir build/generated-headers` 指定的目录。

需要验证编译诊断映射时，运行维护演练命令：

```powershell
python -X utf8 tools/check_header_maintenance.py `
  --compiler g++ `
  --artifact-dir build/header-maintenance
```

`--compiler` 指向支持 `-std=c++17`、`-std=c++23`、`-fsyntax-only` 和 `-I` 参数的 GCC/Clang 兼容编译器。该命令在隔离副本中演练共享几何分布正文，分别检查 C++17 与 C++23 的实际错误行能否映射回来源，再恢复副本并比较两个产物字节。每次使用新的产物父目录；其 `header-maintenance-drill` 子目录必须尚不存在，命令不会覆盖已有演练目录。

显式 CMake 维护目标通过 `-DRANDX_ENABLE_HEADER_TOOLS=ON` 启用：`randx_generate_headers` 写入产物，`randx_check_headers` 运行上述两份头文件维护单元测试及一致性检查。普通配置、构建和安装直接使用已提交产物，生成工具默认关闭，消费者无需 Python。

发布前必须执行生成检查、现有完整测试和发布渠道验收；tag 同时保留维护来源、生成器和正确产物。源码归档保留 `src/header_sources/`，安装包继续交付两份独立头文件与 CMake 配置。生成检查 job 名为 `Header generation checks (Ubuntu)` 和 `Header generation checks (Windows)`；当前 GitHub 分支规则尚未将这些状态配置为合并必需检查。

## 渠道概览

[GitHub Releases](https://github.com/lidaixingchen/RandX/releases/latest) 提供最新正式版。`master` 在发布准备期间可以领先于正式版。主分支 [vcpkg 清单](https://github.com/lidaixingchen/RandX/blob/master/ports/randx/vcpkg.json)和 [xmake 配方](https://github.com/lidaixingchen/RandX/blob/master/packaging/xmake-repo/packages/r/randx/xmake.lua) 登记已有归档的版本。

| 渠道 | 如何获取 | 上游状态（2026-12-13） |
| --- | --- | --- |
| vcpkg | 克隆主分支，指定 `--overlay-ports=ports` | 官方仓库尚未收录 RandX，1.4.2 的 [PR #53027](https://github.com/microsoft/vcpkg/pull/53027) 已关闭，未合并 |
| xmake | 注册主分支的 `packaging/xmake-repo`，指定所需版本 | 1.4.2 的 [PR #10481](https://github.com/xmake-io/xmake-repo/pull/10481) 已合并，[上游配方](https://github.com/xmake-io/xmake-repo/blob/master/packages/r/randx/xmake.lua) 最高登记至 1.4.3 |
| CMake FetchContent | 固定 Git 发布标签 | 与已发布的 Git 标签对应 |

上游 registry 通过 PR 审核接收包定义。CI 工作流 [`packaging-validation.yml`](../.github/workflows/packaging-validation.yml) 从本地 overlay／本地 xmake 仓库安装包，并用 C++17、C++23 消费者编译、链接和运行；该预演不代表上游 registry 已收录相同版本。提交 registry PR 前先核对上表及上游配方，避免重复提交或将旧版审核状态当作当前版本可安装。

## 前置准备

### 本地环境

```powershell
# 必备
git --version           # >= 2.30
xmake --version         # >= 2.8.2（用于 xrepo 验证）

# 可选（用于本地 port 验证，CI 已覆盖）
vcpkg version           # 任意受支持版本
```

### 上游仓库

准备上游贡献时使用已有 fork；若尚无 fork，再创建对应仓库：

- vcpkg：fork [microsoft/vcpkg](https://github.com/microsoft/vcpkg)
- xmake-repo：fork [xmake-io/xmake-repo](https://github.com/xmake-io/xmake-repo)

---

## 发布到 vcpkg 官方 ports

### 1. 准备 port 文件

本仓库的 `ports/randx/` 目录已就绪：
- [`vcpkg.json`](../ports/randx/vcpkg.json) — 包清单
- [`portfile.cmake`](../ports/randx/portfile.cmake) — 发布包安装脚本
- 版本从清单读取，归档地址由 `v${VERSION}` 生成。

### 2. 复制到 vcpkg fork

从 RandX 仓库根目录开始，在同级目录准备个人 fork。下列步骤适用于首次提交 RandX port。

```powershell
$randxRoot = (Get-Location).Path
$version = (Get-Content -Raw ports/randx/vcpkg.json | ConvertFrom-Json).version
$account = gh api user --jq .login
Set-Location ..
gh repo clone "$account/vcpkg"
Set-Location vcpkg
$vcpkgRoot = (Get-Location).Path
.\bootstrap-vcpkg.bat -disableMetrics
git switch -c "add-randx-$version"
Copy-Item -Recurse -LiteralPath "$randxRoot/ports/randx" -Destination ports/randx
git add -- ports/randx
git commit -m "feat(randx): 添加 $version 版本的安装配方"
```

### 3. 生成版本记录

`x-add-version` 从已提交的 port 读取 Git 树，生成 `versions/r-/randx.json` 并更新 `versions/baseline.json`。

```powershell
.\vcpkg.exe x-add-version randx
```

参考模板：[`packaging/vcpkg/versions/`](../packaging/vcpkg/versions/)

### 4. 本地验证

```powershell
.\vcpkg.exe install randx --classic --overlay-ports=ports --triplet x64-windows

# 期望输出：
# -- Installing: include/RandX.hpp
# -- Installing: include/RandX_Cpp17.hpp
# All requested installations completed successfully
```

> `--classic` 必须加：本仓库根目录的 `vcpkg.json` 会让 vcpkg 误入 manifest mode。

除检查头文件外，还需通过安装前缀执行两标准消费者验证。该验证明确选择安装前缀内的 `RandXConfig.cmake`，核对导出 include 目录，运行普通分布、OS 熵初始化的 ChaCha20、连续分流和权重分布。恢复快照后，带权索引与确定性索引抽样的结果及后继状态应能重现。检查还覆盖缺少目标配置时的查找隔离。

```powershell
$prefix = "$vcpkgRoot/installed/x64-windows"
python -X utf8 "$randxRoot/tools/validate_installed_consumers.py" `
  --consumer-source-dir "$randxRoot/examples/consumer_validation" `
  --work-dir "$env:TEMP/randx-vcpkg-consumers" `
  --prefix $prefix `
  --include-root $prefix `
  --toolchain-file "$vcpkgRoot/scripts/buildsystems/vcpkg.cmake" `
  --configuration Release
```

### 5. 提交 PR

```powershell
git add -- versions/r-/randx.json versions/baseline.json
git commit -m "chore(randx): 登记 $version 的版本记录"
git push origin "add-randx-$version"
```

获得上游提交授权后，使用 `gh pr create --draft --repo microsoft/vcpkg` 提交到上游。

---

## 更新 xmake-repo 版本

### 1. 准备 port 文件

本仓库的 `packaging/xmake-repo/packages/r/randx/xmake.lua` 已就绪：
- 含跨平台 OS 熵源链接（Windows `bcrypt` / macOS `Security`）
- 含 C++17、C++23 `on_test` 编译验证
- 按 `add_versions` 维护各版本发布归档的 SHA256

### 2. 复制到 xmake-repo fork

从 RandX 仓库根目录开始执行。

```powershell
$randxRoot = (Get-Location).Path
$account = gh api user --jq .login
Set-Location ..
gh repo clone "$account/xmake-repo"
Set-Location xmake-repo

# 复制本仓库的 port 到 fork（标准目录结构 packages/r/randx/）
New-Item -ItemType Directory -Force -Path packages/r/randx
Copy-Item "$randxRoot/packaging/xmake-repo/packages/r/randx/xmake.lua" packages/r/randx/xmake.lua
```

### 3. 本地验证

```powershell
# 注册本地 fork 作为仓库
xrepo add-repo local-randx "$PWD"

# 安装并触发 on_test
$version = (Get-Content -Raw "$randxRoot/ports/randx/vcpkg.json" | ConvertFrom-Json).version
xrepo install -y "local-randx@randx $version"

# 用包依赖构建并运行两标准消费者
Push-Location "$randxRoot/examples/consumer_validation"
$env:RANDX_PACKAGE_VERSION = $version
xmake build -y randx_consumer_cpp17 randx_consumer_cpp23
xmake run randx_consumer_cpp17
xmake run randx_consumer_cpp23
Pop-Location
```

### 4. 提交 PR

```powershell
git checkout -b "update-randx-$version"
git add packages/r/randx/xmake.lua
git commit -m "chore(randx): 登记 $version 版本"
git push origin "update-randx-$version"
```

获得上游提交授权后，使用 `gh pr create --draft --repo xmake-io/xmake-repo` 提交到上游。

---

## 后续版本发布

### 1. 确认候选源码

同步更新 `CMakeLists.txt`、根 `vcpkg.json`、`Doxyfile`、安装示例、变更记录和路线图。按[开发与验证](开发与验证.md)运行生成、功能、示例、序列和消费验证。将候选提交推送到主分支，等该提交的 CI、性能门禁和文档检查通过。已发布示例仍以主分支 overlay 登记的标签为准。

```powershell
$version = (Get-Content -Raw vcpkg.json | ConvertFrom-Json).version
$candidate = git rev-parse HEAD
git push origin master
gh run list --commit $candidate
```

### 2. 标记通过验收的提交

在取得发布授权并确认对应标签可用后，固定候选提交。保留已发布标签的指向。

```powershell
git tag -a "v$version" $candidate -m "RandX $version"
git push origin "refs/tags/v$version"
```

### 3. 登记归档与包配方

从 GitHub 取得该标签的源码归档。vcpkg 和 xmake 要求在配方中登记这份归档的摘要。配方随后的提交位于主分支，使用者从主分支获取本地配方。

```powershell
$archive = Join-Path $env:TEMP "randx-v$version.tar.gz"
Invoke-WebRequest "https://codeload.github.com/lidaixingchen/RandX/tar.gz/refs/tags/v$version" -OutFile $archive
(Get-FileHash -LiteralPath $archive -Algorithm SHA512).Hash.ToLowerInvariant()
(Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
```

更新 `ports/randx/vcpkg.json` 的版本、`ports/randx/portfile.cmake` 的 SHA512 和 xmake 配方。将新版本的 `add_versions` 放在所有版本的首行，打包验证从第一条记录读取当前版本。版本登记模板供上游提交参考，实际 Git 树由对应 registry 的 `x-add-version` 生成。

### 4. 验证包与发布版本

```powershell
git add -- ports/randx packaging/
git commit -m "chore(packaging): 登记 RandX $version 的发布归档"
git push origin master
gh workflow run packaging-validation.yml --ref master -f "version=$version"
gh run list --commit (git rev-parse HEAD)
```

通过 `gh run watch <运行编号> --exit-status` 核对主分支 CI、Windows 的 vcpkg 安装和两个平台的 xmake 安装。确认消费者从目标版本加载头文件，按变更记录准备中文发布说明，将功能、兼容性及迁移说明链接指向对应标签。

```powershell
gh release create "v$version" --verify-tag --title "RandX $version" --notes-file build/发布说明.md --latest
gh release view "v$version"
```

包管理器上游提交流程见本文的 [vcpkg](#发布到-vcpkg-官方-ports) 和 [xmake](#更新-xmake-repo-版本) 章节，按上游实际收录情况与提交授权单独处理。

---

## CI 工作流说明

文件：[打包验证工作流](../.github/workflows/packaging-validation.yml)

**触发条件**：
- 手动：在 GitHub Actions 页面用 `workflow_dispatch` 触发，可指定 version 参数

**Jobs**：

| Job | Runner | 验证内容 |
|-----|--------|---------|
| `vcpkg-validate` | windows-latest | overlay port 安装；从所选 vcpkg 前缀加载配置，编译、链接并运行 C++17／C++23 消费者 |
| `xrepo-validate` | ubuntu-24.04 + GCC 14、windows-latest + MSVC | 从本地仓库安装指定版本，`on_test` 按 UTF-8 编译双标准片段，通过包依赖构建并运行 C++17／C++23 消费者，核对版本和头文件目录 |
| `summary` | ubuntu-24.04 | 汇总 vcpkg 和 xmake 矩阵的结果到 GitHub Actions Summary |

**失败常见原因**：
- SHA 不匹配 → tarball 与 tag 不对应，重新计算
- `on_test` 编译失败 → 检查 RandX.hpp 是否引入了新依赖或要求更高的 C++ 标准
- GitHub codeload 502 → 重试或等待几分钟

---

## 发布检查清单

发布新版本时，逐项核对：

- [ ] 源码版本、Doxygen、安装示例和包配方已更新
- [ ] ports/randx/portfile.cmake 的 SHA512 已更新
- [ ] packaging/xmake-repo/packages/r/randx/xmake.lua 的 add_versions 已新增
- [ ] CHANGELOG.md 已追加新版本小节
- [ ] 本地 `vcpkg install randx --classic --overlay-ports=ports` 通过
- [ ] CTest 的 `test_build_tree_consumers` 与 `test_installed_consumers` 通过
- [ ] Ubuntu 与 Windows 的 xmake 包依赖均通过 C++17、C++23 消费者验证
- [ ] commit + tag 已推送
- [ ] CI 工作流 Packaging Validation 全绿
- [ ] 正式 Release 的标签、发布说明和下载内容已核对
- [ ] 渠道概览与上游收录状态一致
