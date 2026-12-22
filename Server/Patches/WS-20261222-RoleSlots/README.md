# 角色名额回归测试

适用 WS V10.4。角色列表写入只允许同账号同区 4 个正常、4 个待删除。网关与数据库服使用同一份上限。超限历史账号仍可选择可见角色，遇到 [RoleSlots] overflow 需核查原始记录。补丁不会自动清理历史角色。

## 隔离测试

仅在独立、空白的本机 MySQL 实例中运行。测试会写入合成角色。实例需有与发布版本一致的空表结构、InnoDB、用户名排序规则及索引。在测试实例中运行以下语句，勿连接业务库。

~~~sql
CREATE DATABASE slot_fixture;
CREATE TABLE slot_fixture.role LIKE cqyh_name.role;
~~~

在仓库根目录打开 VS 2022 x64 Native Tools 命令行，将输出写入临时目录。把测试实例的 MySQL 配置文件完整路径和端口分别存入 FIXTURE_CNF 和 FIXTURE_PORT。配置需提供本机隔离实例的 root 连接参数。将配套 libmysql.dll 和依赖放在可搜索路径。

~~~bat
set "MYSQL=Server\NewServer\3rd\mysql-26.10.0"
cl /nologo /EHsc /std:c++20 /utf-8 /UNDEBUG /IServer\NewServer\src /IServer\NewServer\inc\baselib /IServer\Common\define /I"%MYSQL%\include" Server\Patches\WS-20261222-RoleSlots\check.cpp "%MYSQL%\lib\win64\libmysql.lib" /Fo"%TEMP%\role-slots.obj" /Fe:"%TEMP%\role-slots.exe"
"%TEMP%\role-slots.exe" "%FIXTURE_CNF%" %FIXTURE_PORT% run
~~~

首次运行要求 fixture 账号为空。确认 100 轮循环、失败回滚、并发抢最后一个名额、大小写及 81 种列表组合通过。正常停止并重启该测试 MySQL 后单独运行持久化校验。

~~~bat
"%TEMP%\role-slots.exe" "%FIXTURE_CNF%" %FIXTURE_PORT% verify
~~~

## 本机联机复测

用独立临时账号创建 4 角，检查拒绝第 5 角。标记删除、补建、满员拒绝恢复，再腾出名额、恢复、彻底删除临时角。循环 100 轮标记和恢复，每 20 轮重登比对。模拟 5 正常加 3 待删除应收到 4 加 3 并能进图，保留 8 条记录。改回 4 加 4 后正常重启，在选角和进图后复核保存解锁，再清理临时账号。不得用玩家账号模拟超限。
