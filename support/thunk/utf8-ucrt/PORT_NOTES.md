# UCRT port 结构对齐笔记(stdio 域)

对照上游:`/home/cyano/microsoft.windows.sdk.crtsource.10.0.22621.3/c/Source/ucrt/`(路径前缀 `c/Source/ucrt/`)。
状态基线:分支 `u8check`,P0(锁基座+fflush)+ P1(输出字节族)+ P2(输入族 port 引擎)
+ P3(scanf 族 port 引擎)+ msvcrt profile 编译分叉 + P4(musl 通道退役)
+ P5(内存格式化引擎迁移)已完成。

## P5 实施记录(内存格式化引擎迁移)

- 新增 `utf8-ucrt/stdio/memory.cc`:上游 `output.cpp`/`input.cpp` 的内存入口
  (`__stdio_common_v{s,w}printf[_s/_p]`、`__stdio_common_vsnprintf_s`、
  `__stdio_common_v{s,w}scanf`)从流侧 TU 迁出,与流入口共享同一套模板但只实例化
  `string_output_adapter`/`string_input_adapter`。该 TU 不引用 stream/console
  符号,故 `utf8-musl.so` 可直接携带它而不拉入 `fputc/fgetc` 链。
- 新增窄内存通道 `ucrt::vsnprintf`(options `0x2|0x20`)与 `ucrt::vsscanf`
  (options 0、无界长度);`convert/cvt_render.h`、`stdio/wfmt_translate.h`、
  `conio/conio_channel.h`、`utf8-musl/time/strftime.cc` 全部改调 port 通道。
- 退役 musl 内存引擎:`vfprintf/vfscanf/vsnprintf/vsscanf`、`__overflow/
  __towrite/__fwritex`、`ws_wctomb.h`、`internal/intscan.{cc,h}`。仅保留
  `__uflow/__toread`(strtox 的合成 FILE 经 `shgetc` 依赖)。
- `include/thunk/u8crt/musl.h` 删除 stdio 声明块;`utf8-musl.lua` 的共享清单和
  `.so` 目标同步(`.so` 自包含 `memory.cc`,`_UCRT` 由 mingw 头自动定义)。
- 转换级修正(port 行为锚点):
  - `write_stored_string_tchar(char)`:UTF-8 code page 下把 UTF-16 代理对合并为
    单个 code point 再编码(上游逐 wchar 调 `_wctomb_internal`,代理半体必 EILSEQ);
    `%ls` 补充平面由此恢复,`stdio_shell` 的审计用例转绿。
  - `parse_int_from_format_string` 的溢出判断从全局 `errno` 改为
    `_ptd.get_errno().check(ERANGE)`(上游形态;此前会被调用方残留的 ERANGE
    误判,`_ecvt_s` 的零精度路径暴露了它)。
  - 补全 `positional_parameter_base`:上游 371 行的多遍扫描/参数表/一致性校验
    在旧 port 头中缺失,导致 `_p` 系列整体失效。按上游逐函数移植,并补 GCC
    两阶段查找所需的 `using base_type::...`;`conio` 的 `_p` 入口由此恢复。
- 语义对齐 wine 的若干测试锚点(旧 musl 引擎行为退役):
  - 标准引擎不解释 `%N$`(仅 `_p`);`_s`/`_p` 的 `%n` 返回 EINVAL;
  - 精确填满缓冲时 `_p`/legacy 返回计数且不写终止符;`_s` 在 `[count]` 处补终止符;
  - `snprintf`/`_gcvt` 族使用 standard rounding(0x20),conio 透传调用方 options;
  - `vsnprintf_s` 的 maxcount 边界(含 exact-fill)按 wine 判截断。
- 验证:双架构构建/链接全过;`.so`(`--u8crt=y --short-alias=y`)自包含构建,
  导入表无 `fputc/fgetc` 链;i686 逐用例 324 例,失败集从 21 项降至 5 项:
  - 2 项 wide printf 引擎 ud2 旧崩溃:`wide ISO mode ...`、`wide legacy mode (0x4) ...`;
  - 3 项 stream `vfs`/`pf_p` 审计集(`slurp` 根因,非 console 路径未动):
    `shell output is invariant ...`、`shell stream channel ...`、`stdio_ps stream forwarders`。
  `vsnprintf_vsscanf`、conio(14 例)、`_gcvt/_ecvt/_fcvt`、strftime、msvcrt 8 断言全绿。

## P4 实施记录(musl 通道退役)

- 删除 `utf8-musl/stdio/` 通道件:`__stdio_read/__stdio_write/__console_close/
  __console_seek`、`stdin/stdout/stderr` 的 FILE 部件、字节族壳
  (`fflush/fgetc/fgets/fputc/fread/fwrite/ungetc`)。
- 删除 `utf8-musl/ucrt/{console_channel,native_bridge,is_console,utf8_buffer}` 与
  `utf8-musl/unistd/{read,readv,write,writev}`(fd 字节通道的旧实现)。
- **保留**(P5 已替换)`vsnprintf/vsscanf` 及其 FILE 机制依赖:`vfprintf/vfscanf`、
  通用缓冲原语 `__towrite/__toread/__overflow/__uflow/__fwritex`。
- msvcrt overlay 的 open/close 七件从 `musl::console_channel_*` 切到
  `ucrt::console_{open,close}`(与 ucrt overlay 同构);`freopen` 补齐"先关旧 fd
  再注册新 fd"的顺序。
- `ucrt/stdio/fdopen.cc` 去掉 musl 头残留,成为纯 `_fdopen` 委派。
- `include/thunk/u8crt/musl.h` 清理:`g_stdin/stdout/stderr`、`g_fp_from_fd`、
  `console_channel_*`、`vfprintf_to_native/vfscanf_from_native`、unistd 声明、
  `musl_ucrt` 命名空间全部移除。
- `ucrt/stdio/console_channel.test.cc` 重写为 port `console` 断言:实例获取/查找、
  FILE* 与 fd 的同一性、`console_open` 的 GetConsoleMode 门、`console_close` 的
  粘滞位清零、`flush_all` 容忍非 console 实例。`native_bridge.test.cc` 随被测件删除。
- 验证:双架构构建/链接全过;i686 逐用例 326 例(减少的 9 例即退役的 musl 通道/
  bridge 测试),失败集 21 项与 P3 基线逐名相同,零回归。

## P3 实施记录

- `input.cc` 接线:`__stdio_common_vfscanf` / `__stdio_common_vsscanf` / `__stdio_common_vswscanf`
  走上游 `input_processor` 引擎;`__stdio_common_vfwscanf`(真 wide 流)从 port 移除。
- wide 决策(mb 降窄):wide **流**入口由 overlay 的 `wfmt_translate` 把 `%s/%c/%[` 改写为
  `%ls/%lc/%l[` 后调用窄引擎;真 wide 流适配器会因"UTF-8 多字节序列回推不可表达
  (ungetc 单字节契约)"复活 straddle 问题。wide **内存**入口(`vswscanf`)同样降窄:
  上游引擎的 bare-`%s`-in-wide-processor 写 `char*`(泄漏源码形态),而 wine 锚定的
  产品契约写 `wchar_t`,故经 `u16_to_u8` + 翻译格式 + 窄内存引擎还原产品行为。
- `write_character(wchar_t*, char)` 端口修正(转换级偏差,函数级/diff 纪律允许):
  泄漏源码写原始字节并依赖 `isleadbyte()` 单字节伴随;UTF-8 固定 locale 下改为按
  UTF-8 首字节向适配器补齐整序列、`_mbtowc_l` 解码后存 `wide_temp`(与 wine 锚点一致)。
- traits 前转件绑定修正:`_CORECRT_APPLY_TO_MAPPINGS` 的 `getc_nolock`/`ungettc_nolock`
  窄侧改为限定 `ucrt::_fgetc_nolock`/`ucrt::_ungetc_nolock`。此前未限定调用会被 ADL
  拉到全局 mingw dllimport 声明(ucrtbase 原生 nolock 入口),绕过 console 引擎。
- `_getc_nolock` 在 `fgetc.cc` 补为上转 `_fgetc_nolock` 的别名(上游 `<stdio.h>` 内联形态)。
- overlay 四件:secure 选项(0x1,`_s` wrapper 的额外 size_t 实参布局)整调用委派原生;
  其余转 `ucrt::__stdio_common_*`。vsscanf 的有界语义由 `string_input_adapter` 原生承接,
  musl 时代的受限拷贝仿真删除;vswscanf 的 UTF-16→UTF-8 + 翻译 + 窄引擎保留。
- 验证:新增用例 "wide scanf: conversion matrix and input transcoding" 通过;逐用例
  失败集与 P2 基线**逐名相同**(19 FAIL + 2 CRASH,全为 printf 侧审计集),零回归。

## msvcrt 编译分叉记录

- 根因:P2 发现的"msvcrt 模拟分支是死代码"——`libutf8-musl.a` 被两 profile 共享。
- 分叉集 `utf8_ucrt_port_files()`(`utf8-musl.lua`):`mingw/msvcrt.cc` + 14 件
  `utf8-ucrt/stdio/*` 端口归口件从共享库移除,由四个消费目标各自编译:
  `overlay-ucrt` / `thunk-ucrt-u` 用 `_UCRT`,`overlay-msvcrt-os` / `thunk-msvcrt-u`
  用 `__MSVCRT_VERSION__=0x0600`。`console.cc` 与 `convert/*` 保持共享(profile 中立)。
- `msvcrt.cc` 模拟分支改走 `__ms__filbuf`/`__ms__flsbuf` 别名(避开 overlay 同名导出、
  直取 msvcrt.dll 真实导出);`def/{,lib32/}msvcrt.def` 补 `__ms__flsbuf == _flsbuf`。
- `fflush.cc` 双分支:msvcrt.dll 无 `_fflush_nolock` 导出,回退 `__ms_fflush`(同线程
  CS 重入安全;`fflush(nullptr)` 计数仍弃)。
- `corecrt_internal.h::_LocaleUpdate::g_locale_c`:msvcrt flavor 无 create-locale 导出,
  返回 `nullptr`(C locale 的 CRT 约定口径)。
- overlay 13 件(fflush/fgetc/fgets/fputc/fputs/fread/fwrite/getc/getchar/puts/_read/
  ungetc/_write)瘦转发 `ucrt::*`;msvcrt profile 读写侧自此走 port 引擎。
- 链接审计实证:`console-msvcrt.exe` 从 msvcrt.dll 导入 `_filbuf`/`_flsbuf`(模拟分支活);
  `console-ucrt.exe` 从 ucrtbase 导入 `_fgetc_nolock`/`__stdio_common_vfscanf`(委派分支)。


## P2 实施记录

- `console` 实例读侧:`rbuf[4096]/rpos/rlen`(残留)+ `reof/rerr`(粘滞位)+ `rline`(行边界:
  交付整行后同一 read 调用不再阻塞 refill,对齐蓝本 `read_finish`);`refill_nolock` 一次
  ReadConsoleW + 整行 UTF-8 解码(want ≤ rbuf/3 wchar,3 字节/wchar 上界保证不溢出,UTF-8
  序列不跨 refill),代理对补读、`\r` 丢弃、`^D` 置 reof、`\n` 置 rline(同批后续字符仍交付)。
- `ms::_fgetc_nolock` 双版本:UCRT 委派 `__ms__fgetc_nolock`;msvcrt 模拟分支照 mingw-w64
  `_getc_nolock.c`(`--_cnt >= 0 ? *_ptr++ : _filbuf`)。`def/{,lib32/}msvcrt.def` 补
  `__ms__filbuf == _filbuf`(msvcrt.dll 真实导出;P3 又补 `__ms__flsbuf == _flsbuf`)。
- port 归口件:`utf8-ucrt/stdio/{fgetc,fgets,fread,ungetc,_read}.cc`(三段式 + `_internal`/
  ptd/耦合锁;fgetc.cc 含 getc/getchar 前转;ungetc 头插 rbuf、成功清 reof)。
- overlay 七件(fgetc/getc/getchar/fgets/fread/ungetc/_read)瘦转发 `ucrt::*`。
- EOF 路径不碰 errno(决策);`_read` 硬错(total==0 且 rerr)返回 -1。
- 功能验证:双架构构建/链接全过;逐用例 19 FAIL + 2 CRASH 全为预存审计集(vfs==−1 即
  `slurp(fp)` 根因,非 console 路径未动);`test-msvcrt-u` 8 断言全过。读引擎交互路径
  (ReadConsoleW)headless 不可达,归 wineconsole 人工批次。

## 一、musl stdio 残留(P5 后已清零)

### ucrt / msvcrt overlay:通道、scanf、内存格式化全部切 port

| thunk | 现状委派 |
|---|---|
| `ucrt/stdio/fdopen.cc` | 纯 `_fdopen` 委派(`console_open` 注册在 port 侧) |
| `ucrt/stdio/__stdio_common_v{f,vfw,vss,vsw}scanf.cc` | secure 选项委派原生,其余 `ucrt::*` port 引擎 |
| `msvcrt/u/stdio/` 读写侧 13 件 | 瘦转发 `ucrt::*`;open/close 七件走 `ucrt::console_{open,close}` |
| `utf8-ucrt/stdio/memory.cc` | 上游内存入口 + `ucrt::{vsnprintf,vsscanf}` port 通道 |
| `convert/cvt_render.h` / `stdio/wfmt_translate.h` / `conio/conio_channel.h` / `time/strftime.cc` | 改调 `ucrt::vsnprintf`/`vsscanf` |

- musl 内存引擎(`vfprintf/vfscanf/vsnprintf/vsscanf`、`__overflow/__towrite/
  __fwritex`、`intscan`)已删除;`__uflow/__toread` + `shgetc/floatscan` 因
  `strtox` 的合成 FILE 保留。

## 二、缺内部基元(`_filbuf/_flsbuf/_getbuf/_freebuf/_sftbuf`)的评估结论

**结论:对 console 通道不必要,是设计性偏差而非缺口。不为 console 实现这些基元。**

| 上游基元 | 上游职责 | port 对应物 |
|---|---|---|
| `_flsbuf` | 缓冲满→`_write` 回填首字符 | printf 引擎 tail/wbuf 状态机 + `console::putc_nolock` |
| `_filbuf` | 缓冲空→`_read` 返回首字符 | P2:console 读引擎(残留缓冲,见下) |
| `_getbuf`/`_freebuf` | 分配/释放流缓冲 | console 实例构造 / `close()` |
| `_sftbuf` | stdout/stderr 临时缓冲决策 | `standard_stream_should_flush` |

理由:基元唯一职责是管理真实 FILE 的 `_base/_ptr/_cnt`;port 教条下 FILE 不透明,
console 流没有 FILE 缓冲可管。给 console 造假 FILE 喂基元 = 自建无消费者的机器,违反教条。

唯一"借用"点:msvcrt 模拟分支(`ms::_fputc_nolock`/`ms::_fwrite_nolock`)导入 msvcrt.dll 的
`_flsbuf`;P2 的 `ms::_fgetc_nolock` 同理 `--_cnt >= 0 ? *_ptr++ : __ms__filbuf(stream)`。
`_filbuf`/`_flsbuf` 是 msvcrt.dll 真实导出,经 `__ms__` 别名导入即可(def 已补)。
(ucrtbase 不导出 `_filbuf`;UCRT 分支委派已有 def 的 `__ms__fgetc_nolock == _fgetc_nolock`。)

## 三、P2 实质工作 = console 实例加读侧三件

现 `console` 私有字段全为写侧(`tail/tail_len`、`whigh`、`wbuf/wlen`)。需补:

1. **读残留缓冲** `rbuf/rpos/rlen`:移植原 musl fd 读通道逻辑进实例(该通道已随 P4 删除)
   (替代全局 `g_utf8_buffer[fd]` 表)。行缓冲语义保留(`\n`/`^D` 截断,
   `ReadConsoleW` 本就按行)。`ungetc` = 头插 `rbuf`(契约单字符,scanf 反复单字符
   pushback 也覆盖)。
2. **EOF 粘滞位** `reof`:上游是 FILE `_IOEOF`(`clearerr` 清除);console 的 EOF =
   蓝本的 `read_finish`(`^D` 或 `ReadConsoleW` 返回 0)。没有它,P3 scanf 会把 EOF
   误判可重读。
3. **读 error 位**:`ReadConsoleW` 失败须设,否则 scanf 审计集"读错误→EOF vs 崩溃"
   不可区分(wide 引擎 ud2 的近亲)。写侧维持蓝本的静默,与 musl 行为一致。

锁:读引擎全走既有 `guard`/`acquire_guard`,锁序不变(FILE→console 单向)。

**跨边界注意**:上游 `_filbuf` wide 版有双字节跨缓冲 straddle 处理(`filwbuf_context`)。
port 以字节流供给上层时 UTF-8 序列跨残留缓冲耗尽边界的拼接由 `rbuf` 整体持有解决;
**P3 决策为 mb 降窄**,真 wide 流适配器不采用(多字节序列回推不可表达);窄引擎的
`%ls` 写出由 P3 修正的 `write_character(wchar_t*, char)` 按 UTF-8 序列补齐解码。

## 四、diff 纪律

- **函数级可对齐**:P2/P3 沿用 `_fgetc_nolock_internal` + `__crt_cached_ptd_host` +
  `__acrt_lock_stream_and_call` 形态;`input.cc` 已是上游 `input.cpp` 逐行搬。
  校验/锁/ptd 层与上游 diff 完全一致。
- **缓冲操作级不可对齐(不应追求)**:最内层 `stream->_cnt--; *_ptr++` 必然变
  `console->getc_nolock()`,与写侧 `fputc` 既有偏差同构。
- 重点标注对象:上游 `ungetc.cpp` 的 `_ungetc_nolock` `_base == nullptr` 特判分支,
  port 坍缩为"头插 rbuf,满则返回 EOF",diff 时保留上游骨架、逐分支注 port 等价行为。
- 上游 `_flsbuf` 的 read→write EOF 探测(`SetFilePointerEx`/`GetFileSizeEx`)在
  console 通道不存在(读写引擎独立、无共享缓冲);P4 退役完成,逐用例确认无测试依赖该
  转换语义。

## 五、连带义务与已知偏差

- **`clearerr` 缺位**:引入 `reof` 后需 port 一个小的 console 流 `clearerr`
  (overlay 目前无 `clearerr`/`feof`/`ferror`/`fileno`),否则 EOF 粘滞不可清。
- **`_UCRT_VALIDATE_STREAM_ANSI_RETURN` 空实现**:原版依赖 lowio textmode 内部表
  (`_textmode_safe`/`_tm_unicode_safe`),port 读不到;到达 port 的流要么 console
  (构造即字节 ANSI)要么委派原生(原生自校验)。注释在
  `utf8-ucrt/inc/corecrt_internal_stdio.h`。
- **`_flushall` 计数返回值已弃**:`fflush(nullptr)` = `console::flush_all()` +
  `__ms_fflush(nullptr)`,保 0/EOF 契约。
- 上游有、port/overlay 均无的公开面(暂不排期):wide 输入输出件
  (`fgetwc/fgetws/fputws/ungetwc`)、seek 族、`setbuf/setvbuf`、`gets`、`getw/putw`、
  临时文件族 port 件、`closeall`/`stream.cpp` 流表。

## 六、验证基线(截至 P5 完成)

- 双架构构建/链接全过(`test-ucrt-u`/`console-ucrt`/`test-msvcrt-u`/`console-msvcrt`/
  `argv-ucrt`/`argv-msvcrt`/`spawn-echo-ucrt`/`overlay-ucrt`/`overlay-msvcrt-os`);
  i686 `utf8-musl.so`(`--u8crt=y --short-alias=y`)自包含构建。
- 逐用例 i686 324 用例:P5 前失败集 21 项,现为 5 项(2 项 wide 引擎 ud2 旧崩溃 +
  3 项 stream `vfs`/`pf_p` 审计集);`vsnprintf_vsscanf`、conio(14 例)、
  `_gcvt/_ecvt/_fcvt`、strftime、`test-msvcrt-u` 8 断言全绿。
- 链接审计:`libutf8-musl.a` 已无 musl 内存引擎符号和通道符号;
  `utf8-musl.dll` 的 stdio 导入表只有 CRT stub 的 `__stdio_common_vfprintf`,
  无 `fputc/fgetc/fwrite` 链;`utf8-musl.a` 仅保留 `__uflow/__toread`(strtox 底座)。
- `msvcrt profile def 纪律`:只补 msvcrt.dll 真实导出的别名;UCRT-only 导出
  (`_fflush_nolock`/`_fwrite_nolock` 等)只进 api def 的 guard 内,不进 msvcrt def。
- 别名库可能过期(def 改后 touch 不触发重建,需强制重建);链接错误输出含 ANSI
  色码,脚本处理前 `sed 's/\x1b\[[0-9;]*m//g'`。
