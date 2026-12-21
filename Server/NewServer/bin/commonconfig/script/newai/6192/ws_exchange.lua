LoadPackage("error_def.pkg")

local function exchange(option)
    local role=CGameWorld:GetInstance():FindValidRole(get_ctx_role_id())
    if not role then return brvFail end
    local result=role:GetItemBag():ExchangeBichengItem(option)
    local count=option>=181 and 300 or option>=131 and 200 or 100
    local msg
    if result==errSuccess then
        msg=option==51 and "兑换成功，命运武器礼包已放入包裹，右键打开可获得本职业命运武器。" or "兑换成功，所选装备已放入包裹。"
    elseif result==errItemNotEnough then
        msg=option==51 and "幸运币不足，需要100个幸运币。" or "苍月锦不足，需要"..count.."个苍月锦。"
    elseif result==errItemNotFound then
        msg="请将同职业、同部位的"..(option>=181 and "魔龙" or "赤月").."装备放入普通背包。已强化、镶嵌、洗炼或刻印的装备会保留。"
    elseif result==errItemBagFull then
        msg="请至少留出一个包裹空格，兑换材料未扣除。"
    else
        msg="当前无法兑换，请确认状态和与NPC的距离。"
    end
    role:GetScene():Say(role:GetObjID(),cltTvShow,msg)
    if result==errSuccess then return brvSuccess end
    return brvFail
end

-- Derive each branch from the same option ranges as ws_bicheng_policy.h.
local function page(id,title)
    return {batSequencer,{batRoleCheckInteractOption,param={id}},
        {batRoleOpenDialog,param={title,30000,0,0}},{batSelector}}
end
local function leaf(option)
    local name="WsBichengExchange"..option
    _G[name]=function(owner)return exchange(option)end
    return {batSequencer,{batRoleCheckInteractOption,param={option}},{_G[name]}}
end
WsBichengMenu=page(4,strAI6192_15)
local root=WsBichengMenu[4]
table.insert(root,leaf(51))
for tier=0,2 do
    local choices=root
    if tier>0 then
        local group=page(56+tier,_G["strBiTier"..tier])
        table.insert(root,group)
        choices=group[4]
    end
    for slot=0,4 do
        local key=(tier==0 and slot<3) and ("strAI6192_"..(16+slot)) or ("strBiPart"..tier..slot)
        local part=page(tier==0 and (52+slot) or (101+tier*10+slot),_G[key])
        local base=(tier==0 and 60 or tier==1 and 130 or 180)+slot*10
        for job=1,7 do table.insert(part[4],leaf(base+job)) end
        table.insert(choices,part)
    end
end
