-- One call to step advances exactly 1/60 s. Only numbers cross the input boundary.
local L,R,U,D,FIRE,PULSE,PAUSE,START,FOCUS_LOST = 1,2,4,8,16,32,64,128,256
local max,min,abs = math.max, math.min, math.abs
local function clamp(x,a,b) return min(b,max(a,x)) end
local function hit(a,b,r) return (a.x-b.x)^2+(a.y-b.y)^2 <= r*r end
local function roll(n)
    G.seed = (G.seed*48271)%2147483647
    return G.seed%n
end
local function event(bit) G.sfx=G.sfx|bit end
local function add(list,t) list[#list+1]=t end

function reset(seed,best)
    G={mode=0,t=0,seed=seed%2147483646+1,best=best,score=0,stage=1,age=0,
       hp=3,x=192,y=175,inv=0,charge=360,flash=0,gun=0,boost=0,
       combo=1,chain=0,kills=0,sfx=0,prev=0,spawn=20,left=16,
       rocks={},shots={},drops={},sparks={},enemy={},boss=nil}
end

local function burst(a,amount,color)
    for i=1,amount do
        local angle=roll(628)/100
        local speed=0.3+roll(27)/10
        add(G.sparks,{x=a.x,y=a.y,dx=math.cos(angle)*speed,dy=math.sin(angle)*speed,
                      ttl=9+roll(16),color=color})
    end
end
local function scatter()
    for i=#G.sparks,1,-1 do
        local p=G.sparks[i]
        p.x,p.y,p.ttl=p.x+p.dx,p.y+p.dy,p.ttl-1
        if p.ttl<=0 then table.remove(G.sparks,i) end
    end
end
local function damage()
    if G.inv>0 then return end
    G.hp,G.inv,G.combo,G.chain,G.boost=G.hp-1,105,1,0,0
    burst(G,16,1)
    event(4)
    if G.hp==0 then G.mode=3 end
end

local function spawn()
    local g=G
    if g.left<=0 then return end
    g.spawn=g.spawn-1
    if g.spawn>0 then return end
    local big=roll(3)==0
    local r=big and 14 or 8
    local x=18+roll(348)
    if g.left%4==0 then x=g.x end
    add(g.rocks,{x=x,y=-r,r=r,hp=big and 3 or 1,skin=roll(4),lit=0,
                 dx=(roll(11)-5)*0.09,dy=0.46+g.stage*0.145+roll(34)/100})
    g.spawn,g.left=44-g.stage*6+roll(15),g.left-1
end
local function reward(a)
    local g=G
    g.combo=min(5,g.chain>0 and g.combo+1 or 1)
    g.chain,g.kills=115,g.kills+1
    g.score=g.score+(a.r==14 and 150 or 60)*g.combo
    if g.kills%4==0 then
        add(g.drops,{x=a.x,y=a.y,kind=(g.hp<3 and g.kills%8==0) and 1 or 2})
    end
    burst(a,12,0)
    event(2)
end
local function pulse()
    G.flash,G.charge,G.inv=24,0,max(G.inv,55)
    G.enemy={}
    for _,a in ipairs(G.rocks) do
        if a.y>12 then a.hp=0 end
    end
    if G.boss then G.boss.hp=G.boss.hp-6 end
    event(16)
end
local function pilot(keys,edge,tx,ty)
    local g=G
    local function down(b) return keys&b~=0 and 1 or 0 end
    local dx,dy=down(R)-down(L),down(D)-down(U)
    local speed=dx*dy==0 and 2.6 or 1.84
    if tx>=0 and dx==0 and dy==0 then
        dx,dy=tx-g.x,ty-g.y
        speed=min(1,3.4/max(1,math.sqrt(dx*dx+dy*dy)))
    end
    g.x,g.y=clamp(g.x+dx*speed,11,373),clamp(g.y+dy*speed,46,204)
    for _,k in ipairs({'inv','flash','gun','boost','chain'}) do g[k]=max(0,g[k]-1) end
    if g.chain==0 then g.combo=1 end
    g.charge=min(360,g.charge+1)
    if edge&PULSE~=0 and g.charge==360 then pulse() end
    if keys&FIRE~=0 and g.gun==0 then
        local n=g.boost>0 and 1 or 0
        for j=-n,n do add(g.shots,{x=g.x+j*4,y=g.y-8,dx=j*1.1}) end
        g.gun=n==0 and 8 or 6
        event(1)
    end
end
local function shots()
    local g=G
    for i=#g.shots,1,-1 do
        local s=g.shots[i]
        s.x,s.y=s.x+s.dx,s.y-4.6
        local target
        for _,a in ipairs(g.rocks) do
            if a.hp>0 and hit(a,s,a.r+2) then target=a;break end
        end
        local b=g.boss
        if not target and b and abs(s.x-b.x)<24 and abs(s.y-b.y)<11 then target=b end
        if target then
            target.hp,target.lit=target.hp-1,4
            burst(s,3,2)
        end
        if target or s.y<0 or s.x<0 or s.x>384 then table.remove(g.shots,i) end
    end
end
local function rocks()
    local g=G
    for i=#g.rocks,1,-1 do
        local a=g.rocks[i]
        a.x,a.y,a.lit=a.x+a.dx,a.y+a.dy,max(0,a.lit-1)
        if a.x<a.r or a.x>384-a.r then a.dx=-a.dx end
        local collided=hit(a,g,a.r+5)
        if a.hp<=0 then reward(a)
        elseif collided then damage();burst(a,8,0) end
        if collided or a.hp<=0 or a.y>216+a.r then table.remove(g.rocks,i) end
    end
end
local function drops()
    for i=#G.drops,1,-1 do
        local d=G.drops[i]
        d.y=d.y+1
        if hit(d,G,15) then
            if d.kind==1 then G.hp=min(3,G.hp+1) else G.boost=420 end
            G.score=G.score+100
            event(8)
            table.remove(G.drops,i)
        elseif d.y>224 then table.remove(G.drops,i) end
    end
end
local function guardian()
    local g,b=G,G.boss
    if b.hp<=0 then
        g.mode,g.score,g.enemy=4,g.score+2500+g.hp*500,{}
        burst(b,66,0)
        g.boss=nil
        event(32)
        return
    end
    b.y,b.x,b.lit=min(42,b.y+1),192+127*math.sin(g.age/85),max(0,b.lit-1)
    if g.age%64==0 then
        local ang=math.atan(g.y-b.y,g.x-b.x)
        for j=-2,2 do
            add(g.enemy,{x=b.x,y=b.y+5,dx=1.65*math.cos(ang+j*.34),
                         dy=1.65*math.sin(ang+j*.34)})
        end
        event(64)
    end
    if abs(g.x-b.x)<26 and abs(g.y-b.y)<15 then damage() end
    for i=#g.enemy,1,-1 do
        local p=g.enemy[i]
        p.x,p.y=p.x+p.dx,p.y+p.dy
        local collision=hit(p,g,8)
        if collision then damage() end
        if collision or p.y>220 or p.y<0 or p.x<0 or p.x>384 then table.remove(g.enemy,i) end
    end
end
local function advance()
    local g=G
    if g.left~=0 or #g.rocks>0 then return end
    g.age,g.stage,g.spawn=0,g.stage+1,50
    if g.stage==4 then g.boss={x=192,y=-12,hp=48,lit=0}
    else g.left=12+4*g.stage end
    event(32)
end

function step(keys,tx,ty)
    local g=G
    local edge=keys & ~g.prev
    g.prev,g.sfx=keys,0
    if g.mode==0 or g.mode>=3 then
        g.t=g.t+1
        scatter()
        if edge&(START|FIRE)~=0 then
            reset(g.seed+g.t,g.best)
            G.mode,G.prev=1,keys
            event(32)
        end
    elseif keys&FOCUS_LOST~=0 then
        g.mode=2
    elseif edge&PAUSE~=0 or (g.mode==2 and edge&START~=0) then
        g.mode=3-g.mode
    elseif g.mode==1 then
        g.t,g.age=g.t+1,g.age+1
        scatter()
        pilot(keys,edge,tx,ty)
        spawn()
        shots()
        rocks()
        if g.mode==1 then
            drops()
            if g.boss then guardian() else advance() end
        end
        g.best=max(g.best,g.score)
    end
    return G.sfx,G.mode,G.best
end
