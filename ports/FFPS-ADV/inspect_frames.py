from source import *
def placed(j):
    seen=set()
    for _,k,x,y,*_ in frames[j][1]:
        if k in seen:continue
        seen.add(k);name,t,seq,v=objects[k]
        if t==1:yield u16(v,len(v)-2)
        if t==2:
            for id in ids(k):
                if id not in (32,914,1498,862,1495) and max(images[id][:2])>45:yield id;break
def inventory_sheets():
    for name,l in [('title',[0,1,17,30,55,56,31]),('shop',[2,3,4,5]),('night',[6,15,20]),('games',[8,10,11,36,37,38,40,41,42,43,44,45,46,47,48,49,50,51,57,58]),('end',[12,13,16,19,*range(21,30),33,34,35,39,52,53,59,60])]:
        sheet(name,list(dict.fromkeys(i for j in l for i in placed(j))),10,(114,76))
    for name,obs in [('goods',[679,763,772,773]),('room',[392,339,348,349,350]),('alt',[281,282,283,292,293,294,1587,1596,1597,1598,1599,1592,1877])]:
        sheet(name,list(dict.fromkeys(i for k in obs for i in ids(k))),10,(116,78))
if __name__=='__main__':inventory_sheets()
