# 碧橙五格、世界首领和自动拾取

分支为 `1.05`。本目录只存放可复用的校验和部署辅助文件。

## 兑换

NPC 6192 含七个职业的护肩、护腕、披风、玉佩和勋章。每件赤月装备消耗 100 个苍月锦。魔龙消耗同职业、同部位的赤月装备和 200 个苍月锦。苍月消耗对应魔龙装备和 300 个苍月锦。三档勋章为钻石、大师、王者。旧装备放在普通背包，预留一个空位。避免选中已穿戴、仓库和带强化、洗炼、镶嵌等特殊数据的装备。绑定的原装备升级后仍绑定。

`recipes.tsv` 每行依次是菜单编号、前置装备编号、苍月锦数量、产出装备编号、名称、职业。前置为 0 表示只扣材料。对应 `ws_bicheng_policy.h` 的菜单职业顺序与角色枚举顺序不同。

## 服务端

1. 备份角色库和现用文件。正常停服后更新 gameserver64.exe 以及 commonconfig 下的 setting/item.txt、setting/item_armor.txt、setting/ws_auto_loot.txt、script/newai/6192/main.uh、script/newai/6192/ws_exchange.lua 和 script/stringtable/stringtable.lh。保留目标服独立配置，差异较大时按增量合并。
2. 在启动网关前用 `python merge_registry.py 原equipment-template-ids.txt 新文件.txt` 合并装备索引。核对后替换 bin/equipment-template-ids.txt。测试基线增加 31 个编号。新装备包括妖师魔龙肩腕玉佩和七职业苍月肩腕披风玉佩，旧编号 99990772、99990776 和 99971307 不复用。按运行时原有流程重新生成 bin/item-bind-types.txt，确认含 1510116 及新装备。
3. 同步更新客户端。网关程序本身无改动。漏掉装备索引会造成新装备的出站包转换失败。单独回退程序前先评估新道具和存档兼容性。旧程序不能读取 WSLF2NEW 拾取设置。
4. 首领由 world_boss_notice.h 按怪物和场景共同认定。有效击杀在原生掉落外再各生成一堆苍月锦和灵符盒，按原有归属和落地规则处理。额外奖励不参与倍率或大爆重复计算。非掉落击杀和定时清除不发放。以后调整掉落表时，避免给同一个首领再配这两项常规掉落。
5. 在 VS 开发者终端中用 C++20、/utf-8、/EHsc 编译 check.cpp，将 Server/NewServer/inc/gameworld 添加到头文件搜索路径。运行时保留断言。测试覆盖 105 项升级关系、保底数量常量、旧拾取组和取消勾选后的存档恢复。
