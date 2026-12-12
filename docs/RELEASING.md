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

[GitHub Releases](https://github.com/lidaixingchen/RandX/releases/latest) 提供最新正式版。发布准备期间，`master` 可以领先于正式版。[vcpkg overlay](../ports/randx/vcpkg.json) 和 [xmake 本地配方](../packaging/xmake-repo/packages/r/randx/xmake.lua) 登记已有归档的版本。

| 渠道 | 获取方式 | 官方仓库状态（2026-12-13） |
| --- | --- | --- |
| vcpkg | 从 RandX 主分支获取 `ports/randx`，以 overlay 安装 `randx` | [PR #55690](https://github.com/microsoft/vcpkg/pull/55690) 提议以 `lidaixingchen-randx` 首次收录 2.0.0，已进入评审，尚未合并 |
| xmake | 注册 RandX 主分支的 `packaging/xmake-repo`，安装所需版本的 `randx` | [官方配方](https://github.com/xmake-io/xmake-repo/blob/master/packages/r/randx/xmake.lua) 最高登记至 1.4.3。[PR #11489](https://github.com/xmake-io/xmake-repo/pull/11489) 向 `dev` 提议登记 2.0.0，尚未合并 |
| CMake FetchContent | 固定 Git 发布标签 | 对应已发布的 Git 标签 |

表中的 PR 版本记录的是各申请的评审范围。选择 RandX 版本时，以 GitHub Release 和对应的包配方为准。[打包验证工作流](../.github/workflows/packaging-validation.yml) 验证 RandX 仓库自带的配方。官方仓库的可安装版本由各自已合并的配方决定。

## 验证 RandX 仓库自带的配方

在 RandX 主分支根目录运行。vcpkg 使用 Windows 的 `x64-windows` triplet，xmake 可在 Windows 和 Linux 验证。

```powershell
$version = (Get-Content -Raw ports/randx/vcpkg.json | ConvertFrom-Json).version
vcpkg install randx --classic --overlay-ports=ports --triplet x64-windows
xrepo add-repo local-randx "$PWD/packaging/xmake-repo"
xrepo install -y "local-randx@randx $version"
```

根目录含项目清单，使用 `--classic` 才能按命令行指定包名安装。完整验证由打包验证工作流执行，同时检查安装版本、头文件目录、CMake 配置与 C++17／C++23 消费者。

## 准备上游变更

在已发布归档并登记 RandX 自带配方后，再准备上游变更。使用已有 fork 和独立克隆，将官方仓库和 fork 分别配置为 `origin` 和 `fork`。缺少克隆时，用 `gh repo clone` 克隆官方仓库，再添加指向已有 fork 的 remote。

开始前检查同一个包的开放申请，查看目标分支、源 fork 和源分支。将查到的编号和官方仓库名分别赋给 `$prNumber` 和 `$upstreamRepository`，再查询具体分支信息。

```powershell
gh pr list --repo microsoft/vcpkg --state open --search 'randx in:title'
gh pr list --repo xmake-io/xmake-repo --state open --search 'randx in:title'
gh pr view $prNumber --repo $upstreamRepository --json state,isDraft,baseRefName,headRefName,headRepositoryOwner,reviewDecision
```

已有开放 PR 时，检出其源分支，处理评审反馈并向同一分支推送。评审中的版本随维护者确认的范围更新。若已有申请继续按原版本评审，待它合并后再从最新目标分支准备下一版。当前无同一包的开放申请时，从最新目标分支创建新工作分支。进入上游克隆前，从 RandX 主分支根目录记录发布版本和源码位置。

```powershell
$randxRoot = (Get-Location).Path
$version = (Get-Content -Raw ports/randx/vcpkg.json | ConvertFrom-Json).version
```

## 发布到 vcpkg 官方 ports

### 1. 更新官方端口

以最新 `origin/master` 为基础，在 `ports/lidaixingchen-randx/` 维护 `vcpkg.json`、`portfile.cmake` 和 `usage`。已有申请时，以 PR 的端口为基础吸收最新 `master`，使用 `git diff origin/master...HEAD` 检查申请范围。

- 清单里的包名为 `lidaixingchen-randx`。按目标归档更新版本和 SHA512，保留 CMake 辅助端口依赖。
- `portfile.cmake` 以 Release 配置安装头文件、修正 CMake 导出路径，并安装许可证及 `usage`。显式关闭测试、基准、示例和头文件维护工具。
- `usage` 说明 `find_package(RandX CONFIG REQUIRED)`、两个 CMake 目标及其配套头文件，并提示 MSVC 使用 `/utf-8`。

### 2. 生成版本记录

在 vcpkg 克隆根目录格式化端口清单并提交端口改动。版本记录使用目标分支已有登记作为基础。首次收录时只添加本次送审的版本，后续更新保留已合并的记录。

```powershell
$officialPort = 'lidaixingchen-randx'
$vcpkgRoot = (Get-Location).Path
.\bootstrap-vcpkg.bat -disableMetrics
.\vcpkg.exe format-manifest "ports/$officialPort/vcpkg.json"
git add -- "ports/$officialPort"
git commit -m "feat($officialPort): 登记 RandX $version"
.\vcpkg.exe x-add-version $officialPort
```

修改已有 PR 中同一条尚未合并的版本记录时，用 `x-add-version $officialPort --overwrite-version` 刷新该记录。按上游 PR 检查清单运行 `x-add-version --all` 复核，确认改动只涵盖提交的端口、`versions/l-/lidaixingchen-randx.json` 和 `versions/baseline.json`。提交两处版本记录。

### 3. 验证官方端口

在 MSVC 开发者 PowerShell 中执行。直接安装官方克隆中的候选端口，再使用该安装前缀验证消费者。

```powershell
$triplet = 'x64-windows'
.\vcpkg.exe install $officialPort --classic --triplet $triplet --enforce-port-checks
$prefix = "$vcpkgRoot/installed/$triplet"
python -X utf8 "$randxRoot/tools/validate_installed_consumers.py" `
  --consumer-source-dir "$randxRoot/examples/consumer_validation" `
  --work-dir "$env:TEMP/randx-vcpkg-consumers" `
  --prefix $prefix `
  --include-root $prefix `
  --generator Ninja `
  --compiler cl `
  --toolchain-file "$vcpkgRoot/scripts/buildsystems/vcpkg.cmake" `
  --configuration Release
```

确认两份头文件、许可证、`usage` 与 `RandXConfig.cmake` 已安装，两标准消费者通过。再用临时清单、候选 vcpkg 提交作为 registry baseline 和 `x64-windows-static` triplet 验证版本解析及消费者构建。

### 4. 提交或更新 PR

获得上游提交授权后，把工作分支推到 fork。更新已有 PR 时，推送到该 PR 的源分支并用 `gh pr checks <PR编号> --repo microsoft/vcpkg` 核对结果。首次提交申请时，用 `gh pr create --draft --repo microsoft/vcpkg --base master --head <fork账号>:<工作分支>` 创建草稿，附上验证结果。

---

## 更新 xmake-repo 版本

### 1. 增量更新官方配方

从官方仓库取得最新 `dev`。现有 PR 的源分支应吸收最新 `origin/dev`；新申请从最新 `origin/dev` 创建分支。编辑官方仓库的 `packages/r/randx/xmake.lua`，在现有 `add_versions` 列表中加入目标发布归档的版本和 SHA256。

保留已登记版本、低于 API 28 的 Android 兼容处理、macOS／iOS 的 `Security` 框架链接以及 Windows／MinGW 的 `bcrypt` 链接。按目标版本的需要调整测试片段，保留 MSVC 所需的 UTF-8 编译配置。

### 2. 验证官方配方

在 xmake-repo 候选克隆根目录运行。在隔离的 xmake 环境中将候选克隆注册为 `local-randx`，确认消费者解析到该仓库的目标版本。

```powershell
xmake l scripts/check_versions.lua randx
xmake l scripts/test.lua --shallow -vD randx
xrepo add-repo local-randx "$PWD"
xrepo install -y "local-randx@randx $version"
xrepo fetch --json "local-randx@randx $version"

Push-Location "$randxRoot/examples/consumer_validation"
$env:RANDX_PACKAGE_VERSION = $version
xmake build -y randx_consumer_cpp17 randx_consumer_cpp23
xmake run randx_consumer_cpp17
xmake run randx_consumer_cpp23
Pop-Location
```

核对 `xrepo fetch` 返回的版本和两份头文件安装目录。检查 PR 的平台矩阵，涉及平台兼容处理时核对 Android 和 Apple 平台的对应验证。

### 3. 提交或更新 PR

提交 `packages/r/randx/xmake.lua` 的变更。获得上游提交授权后，把工作分支推到 fork。更新已有 PR 时，推送到该 PR 的源分支并用 `gh pr checks <PR编号> --repo xmake-io/xmake-repo` 核对结果。新申请使用 `gh pr create --draft --repo xmake-io/xmake-repo --base dev --head <fork账号>:<工作分支>`，附上两标准消费者和相关平台的验证结果。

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

更新 `ports/randx/vcpkg.json` 的版本、`ports/randx/portfile.cmake` 的 SHA512 和 xmake 配方。将新版本的 `add_versions` 放在所有版本的首行，打包验证从第一条记录读取当前版本。

将本地端口加入暂存区后，用 `git write-tree --prefix=ports/randx/` 取得端口目录的 Git 树。把它和版本写入 `packaging/vcpkg/versions/randx.json` 的首条记录，保留已发布版本，同时更新同目录的 `baseline.fragment.json`。官方 vcpkg 端口及其版本记录在上游克隆中单独维护。

### 4. 验证包与发布版本

```powershell
git add -- ports/randx packaging/
git commit -m "chore(packaging): 登记 RandX $version 的发布归档"
git push origin master
gh workflow run packaging-validation.yml --ref master -f "version=$version"
gh run list --commit (git rev-parse HEAD)
```

通过 `gh run watch <运行编号> --exit-status` 核对主分支 CI、Windows 的 vcpkg 安装和两个平台的 xmake 安装。确认消费者从目标版本加载头文件，按变更记录准备中文发布说明，将功能、兼容性及迁移说明链接指向对应标签。Benchmark 与 PractRand 的计划和测量记录按运行尝试编号配对。若需要重新验证，请选择“重新运行所有作业”。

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
- [ ] 已根据官方仓库配方和 PR 核对渠道状态
