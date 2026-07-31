# xassets CI 构建说明

本文说明 xassets ARM 自动构建的触发条件、工具链来源、缓存和产物。

## 1. 触发条件

CI 只在向 xassets 仓库推送 Git Tag 时触发。普通分支 push 不触发构建。

建议在 `main` 最新提交上创建 Tag：

```bash
git fetch origin main --tags
git tag -a V2.3.37 origin/main -m "V2.3.37"
git push origin V2.3.37
```

Tag 必须指向包含当前 CI 文件的提交。Tag 名只允许字母、数字、点、下划线、
加号和减号。

## 2. 构建命令与版本

CI 执行仓库根目录下的：

```bash
./build-ARM.sh
```

CI 使用 `CI_COMMIT_TAG` 作为包版本。例如 `V2.3.37` 生成：

```text
dist/ARM-V2.3.37_XAS.tgz
dist/ARM-V2.3.37_XAS.md5
```

手工执行 `./build-ARM.sh` 时，脚本优先使用当前提交的精确 Tag；当前提交没有
精确 Tag 时，保持原有行为，使用最近的 Tag。

## 3. 工具链来源

CI 使用与开发环境 `/usr/local/sdk-xbm` 对应的 SDK：

```text
http://pub.yanfa.xbrother.com/develop/compiler_tool/cpp/sdk-xbm.tgz
SHA256: b3cb231df17eedf1eb177b45cdfa304a7db90913aff5aa9e89a74c005d51b880
```

归档必须包含：

```text
arm-linux-gcc
arm-linux-g++
arm-linux-strip
pkg-config
```

CI 在编译前执行最小 ARM 程序的编译、链接和 strip 测试。旧链接器所需的
glibc 运行环境及固定版本 CMake 也会经过 SHA256 校验。

## 4. 工具链缓存

Runner 优先使用：

```text
/opt/xassets-ci-toolchains
```

该目录不可写时使用 GitLab 项目缓存：

```text
.ci-cache/toolchains
```

缓存有效时不会重复下载；缓存缺失、损坏或校验失败时自动重新下载并解压。

## 5. 符号和 strip

`build-ARM.sh` 必须成功执行 `arm-linux-strip`，否则 Job 失败。

SDK 中的 `dump_syms` 可能是 ARM 程序，不能在 x86 Runner 上运行。只有 Runner
存在可运行的宿主机 `dump_syms` 时才生成符号文件；缺少符号文件不影响安装包。

## 6. CI 产物

Job 保存一周：

```text
dist/*.tgz
dist/*.md5
ci-output/xassets/
```

报告包括工具链信息、构建日志、Tag 与提交信息、产物大小、SHA256 和 ARM 文件
类型。CI 同时校验生成包的 MD5。
