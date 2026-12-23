# 修复油回归

使用与目标登录器配套的本地构建数据，在仓库根目录执行。测试只连接本机临时 TCP 端口，无需账号或游戏服。

```powershell
dotnet run --project Server/Tools/SwvenClientSync/RepairOil/RepairOil.csproj -c Release "-p:SwvenTables=$InputRoot/SwvenAdapter/payload/keys/swven_multi_tables.bin"
```

将 $InputRoot 设为本地 login-dotnet8 构建目录。测试直接编译当前适配器源码，不读取 RepairFreeze 旧版快照。

9.8.18 实机使用修复油时，两次请求均为 F4 00 00 00，表示已装备的武器。回归用例将两条请求与五条合成移动消息连续写入，检查 WS 侧收到两条 F2 00 00 00 和原顺序移动消息，再检查分包、背包位置、常规修理、心跳和退出。

服务端 344 的结果值为 0 或 1。客户端 347 的长度及转换已有测试，提示内容仍需实机确认。验收时记录武器持久上限、油的数量、成功或失败提示，并立即走动。修复油成功增加持久上限，当前持久不一定变化。
