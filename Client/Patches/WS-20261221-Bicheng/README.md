# 七职业客户端增量

用 `python prepare_tables.py 原表目录 新输出目录` 生成 11 个表。输入为已合并自动补给提示修复的七职业客户端原表。脚本检查文件摘要，仅追加审核过的新行。若基线变化，应先对比表头、现有编号和 rows.json。输出目录必须是新目录。

- AssistDrop 组 1272 为武技书页，1273 为九档元宝袋，1274 为灵符盒。默认开启拾取和珍贵标记，禁止自动分解。
- 五份 item 增补缺失的元宝袋及灵符盒。五份 item_armor 补齐 31 个装备模板，使用原职业外观。名称、职业、部位和新增属性与服务端一致。
- 用项目配置工具回包至 MMOGame/Config/00000.pak 并完整回读。验收基线共 359 个成员，只有上述 11 个表变化。验收包 SHA-256 为 `EF725EF8D19A7E55426C2F7727D3C5345DB93A253A761455A99200AB7DD021BF`。
- 在 SwvenAdapter/bootstrap.zip 更新 patches/MMOGame/Config/00000.pak，同时更新 bootstrap.manifest.json 对应长度及摘要。正式发版另行构建，沿用已验收的多开强化列表修复。在 SwvenBootstrap.cs 的 migrateEquipment 分支保留 V9.8.10 原包以及上一轮验收配置 `78929D523006A43FC5AD9D12EEE4076F1E817B2F6D0D22FCD27AF0A68065B747` 的迁移，保留未知配置备份和确认。
- 登录器和 CQYHData/bootstrap.zip 必须配套。上线前同步更新服务端物品、拾取及网关登记。测试七职业面板、三项拾取开关、勋章、连续兑换、开盒和重登。
