# 自动补给换图提示

关闭 F12 的自动购买消耗品和战具后，玩家反馈换图红字消失。服务端探针开启两项购买选项、关闭自动战斗，六次换图均未收到随身商店报错。客户端配置中手动商店和自动补给共用同一句文案，按键名定向处理。

运行 `python prepare_tables.py 原表目录 全新输出目录` 生成五张 StringMap。脚本只清空 `MMOGame.GameSetting.ErrorInfo.AutoSupplyMapCannotUsed` 两列译文，保留键和制表符。手动商店键 `MMOGame.EasyShop.errNoAutho3` 必须保持原文。自动战斗中也会静默此条，地图购买限制不变。

## 合入下一版

1. 以目标发布包的原表为输入，用项目配置工具回包到 MMOGame/Config/00000.pak。回读后，五张表各只能改变一行，其余成员应保持不变。
2. 同步替换登录器 SwvenAdapter/bootstrap.zip 的 patches/MMOGame/Config/00000.pak 和 bootstrap.manifest.json 中对应长度及摘要。V9.8.10 原包 SHA-256 为 `7E16526C88F519C3A81C93FB661E664497C467D1F157AF52BE8DBFA4B7D2B3FE`。把该已知旧包加入 SwvenBootstrap.cs 的 migrateEquipment 分支，保留原有备份、摘要复核和未知配置保护。
3. 使用新版本号构建并同步生成更新清单，保持云端配置和登录器内置版本一致。旧登录器可能还原本地单独覆盖的配置。
4. 验收时保留两项自动购买开关，关闭自动战斗后往返换图，再在禁用场景手动打开商店。前者应静默，后者应正常提示。另检查缺钱、售罄和满包提示。
