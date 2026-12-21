# 卧龙山庄客户端配置

从已合并 WS-20261221-Bicheng 的同一套客户端读取五份 item_armor 表及 scene.txt，保留 UTF-16 文件头。使用以下命令在新目录生成六张表。

```powershell
python prepare_tables.py 原表目录 新表目录
```

工具核验输入与输出摘要。地图 140 保留 MirAct42 及其地形，只改显示名称和等级字段。装备表补齐独立的女妖师衣服编号、魔龙头盔和缺失星王武器。旧号 99990773 与 99990775 在服务端已被其他装备占用，不能用客户端同号替代。

用项目配置打包工具替换对应六张表。配套更新登录器资源包 patches/MMOGame/Config/00000.pak、bootstrap.manifest.json、SwvenPakApproval.SceneSha256 及 SwvenBootstrap 的旧包迁移列表。需要保留已合并前序更新的 bootstrap.zip，不能拿旧版外发压缩包直接配新清单。新配置的地图摘要为 `47EAFCFBEDA759BA75543D851D99985C2E6CD058B52310C95EC27AB4E3EA69B0`。登录器内置的校验接口已核对，未跳过校验。

联机验收请分别观察七职业男女武器、衣服，首领披风、时装、幻翼及头盔。角色外观走 64，查看装备走 34/35，时装和幻翼沿用当前客户端适配层的 907 转发。还应核对名字、敌对目标选择与跨屏重现。

## 小地图和常驻 NPC

地图 140 使用 MirAct42。仅更新 scene.txt 和 MirAct42.volume 后，客户端仍会显示「比奇旧世」。发布时还需同时更新 MMOGame/CookedPC 中的两个包。

- 00004.pak 中的 MirAct42_LD.udk 改一处场景标题。
- 00016.pak 中的 GlobalMapsInfos.upk 改四处名称，MirAct42.volume 的 DisplayName 改为「卧龙山庄」，MirAct42.npc 清空旧的 7 个标记。游戏服同步跳过地图 140 的静态 NPC。

先备份两个原包。在此目录使用 .NET 8，指定已构建的 Wushuang.Launcher.Core.dll 和分别存放原包、输出包的目录。输出目录中不能有同名文件。

~~~powershell
foreach ($name in '00004.pak','00016.pak') {
    dotnet run --project MapPatch -c Release "-p:LauncherCoreDll=$coreDll" -- "$sourceDir\$name" "$outDir\$name"
    if ($LASTEXITCODE) { throw "地图包生成失败 $name" }
}
~~~

工具接受已核对的原始基线，也兼容仅更新过 volume 和 npc 的旧验收包。遇到未知版本或已经更新过的场景标题会拒绝生成。检查所有成员通过后再替换两个包。关闭客户端后重新启动，进图检查小地图名称和 NPC 标记。对外更新时请从正式基线生成两份补丁，并同步更新文件清单和签名。
