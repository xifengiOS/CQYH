using CqyhConsole.Core;
namespace CqyhConsole.Ui.Pages;
public sealed class GmPage:PageBase
{
    readonly CheckBox allow=new(){Text="允许普通玩家使用游戏命令（全区）",AutoSize=true};
    readonly CheckBox level55=new(){Text="新角色首次上线 55 级（仅创建时生效）",AutoSize=true};
    readonly CheckBox testMode=new(){Text="测试模式：新建角色送50000元宝 + 5000万金币（仅一次）",AutoSize=true};
    readonly CheckBox autoLearn=new(){Text="到达等级自动获得未学技能（默认关闭）",AutoSize=true};
    readonly TextBox names=new(){Multiline=true,ScrollBars=ScrollBars.Vertical,Width=400,Height=200};
    readonly TextBox privilegePrice=new(){Width=160,MaxLength=10,Text=PrivilegePrice.Default.ToString()};
    readonly NumericUpDown privilegeDays=new(){Width=90,Minimum=1,Maximum=365,Value=PrivilegePrice.DefaultDays};
    readonly CheckBox weaponRateEnabled=new(){Text="启用三爷每点自定义成功率",AutoSize=true};
    readonly FlowLayoutPanel[] weaponRateRows=Enumerable.Range(0,7).Select(_=>new FlowLayoutPanel{AutoSize=true,WrapContents=false}).ToArray();
    readonly Label status;
    public GmPage(ConsoleApp app):base(app)
    {
        Add(Theme.Hint("使用服务端已有 bGmComandEnable 和 GmRoleName 配置；GM按游戏角色名匹配。关闭普通玩家命令后仅名单内角色可通过这层检查。保存自动备份，正常重启后生效。"));
        status=Add(new Label{AutoSize=true,MaximumSize=new Size(1000,0)});Add(allow);
        var commandStatus=Add(new Label{AutoSize=true});
        var load=Theme.Ghost("重新读取命令权限");
        var save=Theme.Ok("保存命令权限和GM名单");
        Add(ButtonRow(save,load));
        Add(new Label{Text="GM角色名：每行一个，最多10个。",AutoSize=true});
        Add(names);
        var path=CommandSettings.PathFor(App.Settings);
        void ShowAccess(CommandAccess value)
        {
            allow.Checked=value.AllowPlayers;
            names.Lines=value.Gms;
            commandStatus.Text=(value.AllowPlayers?"已保存：允许普通玩家使用命令":"已保存：仅限GM名单")+"。正常重启服务后生效。"+path;
        }
        void LoadAccess()
        {
            try { ShowAccess(CommandSettings.Read(path)); save.Enabled=true; }
            catch(Exception e) { save.Enabled=false; commandStatus.Text="读取命令权限失败："+e.Message; }
        }
        void MarkChanged(object? sender, EventArgs args) =>
            commandStatus.Text="命令权限或名单尚未保存，请点击下方“保存命令权限和GM名单”。";
        allow.CheckedChanged+=MarkChanged;
        names.TextChanged+=MarkChanged;
        load.Click+=(_,_)=>LoadAccess();
        save.Click+=(_,_)=>{
            try {
                if(path!=CommandSettings.PathFor(App.Settings))throw new InvalidOperationException("区服已切换，请重新打开此页。");
                ShowAccess(CommandSettings.Save(path,allow.Checked,names.Lines));
                App.AppendRun(commandStatus.Text);
            } catch(Exception e) { MessageBox.Show(this,e.Message,"命令权限保存失败"); }
        };
        LoadAccess();
        var payRate=new NumericUpDown{Minimum=1,Maximum=1000,Value=1,Width=90};
        var saveRate=Theme.Ok("保存元宝比例");
        var ratePath=Path.Combine(App.Settings.SettingDir,"ws_yuanbao_rate.txt");
        try{
            if(File.Exists(ratePath))payRate.Value=int.Parse(File.ReadAllText(ratePath).Trim());
        }catch(Exception){status.Text="请检查元宝比例文件";payRate.Enabled=false;}
        Add(Theme.Hint("买元宝 · 最低 30 元。每 1 元兑换的元宝数，保存后只影响新订单。首次使用请先保存。"));
        var rateRow=new FlowLayoutPanel{AutoSize=true,WrapContents=false};
        rateRow.Controls.Add(payRate);rateRow.Controls.Add(saveRate);Add(rateRow);
        saveRate.Click+=(_,_)=>{
            try{
                if(!payRate.Enabled || !Directory.Exists(App.Settings.SettingDir) ||
                   ratePath!=Path.Combine(App.Settings.SettingDir,"ws_yuanbao_rate.txt"))
                    throw new InvalidOperationException("请核对当前区服配置目录和元宝比例文件");
                var temp=ratePath+"."+Guid.NewGuid().ToString("N")+".tmp";
                File.WriteAllText(temp,((int)payRate.Value).ToString(System.Globalization.CultureInfo.InvariantCulture));
                if(File.Exists(ratePath))File.Replace(temp,ratePath,ratePath+".bak");
                else File.Move(temp,ratePath);
                status.Text=$"已保存充值比例，1 元兑换 {payRate.Value} 元宝";
            }catch(Exception ex){MessageBox.Show(this,ex.Message,"元宝比例保存失败");}
        };
        Add(testMode);Add(level55);
        var saveTest=Theme.Ok("保存新角色设置");saveTest.Click+=(_,_)=>{
            try{if(NewRoleTestMode.Read(App.Settings)!=testMode.Checked)NewRoleTestMode.Save(App.Settings,testMode.Checked);
                if(NewRoleTestMode.ReadLevel55(App.Settings)!=level55.Checked)NewRoleTestMode.SaveLevel55(App.Settings,level55.Checked);
                status.Text=$"赠送{(testMode.Checked?"已开启":"已关闭")}，新角色55级{(level55.Checked?"已开启":"已关闭")}。只对之后创建的角色生效。";App.AppendRun(status.Text);}
            catch(Exception e){MessageBox.Show(this,e.Message,"测试开关保存失败");}
        };Add(ButtonRow(saveTest));
        Add(autoLearn);
        Add(Theme.Hint("只控制到级自动获得新技能。关闭不会删除已学技能；已学技能仍按角色等级自动升级，使用技能书新学的技能也立即提升到当前可达等级。新角色七职业入门技能照常赠送。保存后下一次上线或升级时按开关执行。"));
        var saveAutoLearn=Theme.Ok("保存到级自动学习开关");saveAutoLearn.Click+=(_,_)=>{
            try{AutoLearnSkills.Save(App.Settings,autoLearn.Checked);status.Text="到级自动获得新技能已"+(autoLearn.Checked?"开启":"关闭")+"；已学技能升级不受影响。";App.AppendRun(status.Text);}
            catch(Exception e){MessageBox.Show(this,e.Message,"自动学习设置未保存");}
        };Add(ButtonRow(saveAutoLearn));
        Add(new Label{Text="全区经验 / 怪物爆率（正常停服后保存，重启生效）",AutoSize=true});
        Add(Theme.Hint("经验选项是相对怪物原始基础经验的最终倍率，不是在当前倍率上叠乘。例如：当前20倍改为5倍，经验会降为原来的1/4；1倍改为5倍才是增加5倍。角色等级差、组队、双倍经验储备等仍另行计算。"));
        var expRow=new FlowLayoutPanel{AutoSize=true};var dropRow=new FlowLayoutPanel{AutoSize=true};
        foreach(var value in WorldRates.Experience)expRow.Controls.Add(new RadioButton{Text=value+"倍经验",Tag=value,AutoSize=true});
        foreach(var value in WorldRates.Drops)dropRow.Controls.Add(new RadioButton{Text=value+"倍爆率",Tag=value,AutoSize=true});
        Add(expRow);Add(dropRow);
        try{var rates=WorldRates.Read(App.Settings);foreach(RadioButton b in expRow.Controls)b.Checked=(decimal)b.Tag! ==rates.Exp;foreach(RadioButton b in dropRow.Controls)b.Checked=(decimal)b.Tag! ==rates.Drop;}catch(Exception e){status.Text=e.Message;}
        var saveRates=Theme.Ok("保存经验与爆率");saveRates.Click+=(_,_)=>{
            try{MysqlMaintenance.EnsureServicesStopped(App.Settings);var e=expRow.Controls.OfType<RadioButton>().Single(b=>b.Checked);var d=dropRow.Controls.OfType<RadioButton>().Single(b=>b.Checked);WorldRates.Save(App.Settings,(decimal)e.Tag!,(decimal)d.Tag!);status.Text="倍率已备份保存，启动后生效。20倍经验须使用配套新版GS。";}
            catch(Exception e){MessageBox.Show(this,e.Message,"倍率未保存");}
        };Add(ButtonRow(saveRates));
        Add(new Label{Text="玛法至尊：售价与有效期（称号、特权同期限；保存后下一次购买/续费生效）",AutoSize=true});
        var privilegeRow=new FlowLayoutPanel{AutoSize=true};
        privilegeRow.Controls.Add(new Label{Text="售价（元宝）",AutoSize=true,Padding=new Padding(0,5,0,0)});
        privilegeRow.Controls.Add(privilegePrice);
        privilegeRow.Controls.Add(new Label{Text="有效期（天）",AutoSize=true,Padding=new Padding(12,5,0,0)});
        privilegeRow.Controls.Add(privilegeDays);Add(privilegeRow);
        Add(Theme.Hint("默认7天（一周），按购买时刻连续计时。0元宝表示免费。续费在原到期时间上累加，称号同步延长。修改不重置已购玩家剩余时间；需配套新版GS。"));
        var savePrice=Theme.Ok("保存玛法至尊售价与时长");savePrice.Click+=(_,_)=>{
            try{PrivilegePrice.Save(App.Settings,privilegePrice.Text,(int)privilegeDays.Value);var v=PrivilegePrice.ReadOptions(App.Settings);privilegePrice.Text=v.Price.ToString();privilegeDays.Value=v.Days;status.Text=$"玛法至尊已保存：{v.Price}元宝 / {v.Days}天，下一次购买或续费生效，称号同期限。";App.AppendRun(status.Text);}
            catch(Exception e){MessageBox.Show(this,e.Message,"特权配置未保存");}
        };Add(ButtonRow(savePrice));
        Add(new Label{Text="三爷武器升级：每点本次成功率",AutoSize=true});Add(weaponRateEnabled);
        for(int i=0;i<7;i++){
            var row=weaponRateRows[i];row.Controls.Add(new Label{Text=$"+{i} → +{i+1}",Width=90,Padding=new Padding(0,5,0,0)});
            for(int rate=10;rate<=100;rate+=10)row.Controls.Add(new RadioButton{Text=rate+"%",Tag=rate,AutoSize=true});Add(row);
        }
        weaponRateEnabled.CheckedChanged+=(_,_)=>{foreach(var row in weaponRateRows)row.Enabled=weaponRateEnabled.Checked;};
        Add(Theme.Hint("每行独立单选。关闭自定义时沿用原材料算法；开启后该百分比直接作为本次成功率，不是累计概率或倍率。黑铁持久、首饰属性选择仍生效；免费/10万/300万取回共用，300万失败不碎但仍需试刀。保存后下一次取回判定生效，已取出待试刀结果不变。需配套新版GS。"));
        var saveWeapon=Theme.Ok("保存三爷升级成功率");saveWeapon.Click+=(_,_)=>{
            try{var rates=weaponRateRows.Select(row=>(int)row.Controls.OfType<RadioButton>().Single(b=>b.Checked).Tag!).ToArray();WeaponUpgradeRates.Save(App.Settings,new(weaponRateEnabled.Checked,rates));status.Text="三爷升级成功率已备份保存，下一次取回判定生效。";App.AppendRun(status.Text);}
            catch(Exception e){MessageBox.Show(this,e.Message,"升级概率未保存");}
        };Add(ButtonRow(saveWeapon));
        LoadData();
    }
    void LoadData(){try{testMode.Checked=NewRoleTestMode.Read(App.Settings);level55.Checked=NewRoleTestMode.ReadLevel55(App.Settings);autoLearn.Checked=AutoLearnSkills.Read(App.Settings);var privilege=PrivilegePrice.ReadOptions(App.Settings);privilegePrice.Text=privilege.Price.ToString();privilegeDays.Value=privilege.Days;var weapon=WeaponUpgradeRates.Read(App.Settings);weaponRateEnabled.Checked=weapon.Enabled;for(int i=0;i<7;i++){weaponRateRows[i].Enabled=weapon.Enabled;foreach(var b in weaponRateRows[i].Controls.OfType<RadioButton>())b.Checked=(int)b.Tag! == weapon.Percent[i];}}catch(Exception e){status.Text=e.Message;}}
    public override void Bind(RuntimeSnapshot s){}
}
