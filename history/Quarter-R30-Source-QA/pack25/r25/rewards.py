from more import *
def item(i):return copy('staff2')+f' b20297a4={i:x} '
def deliver(q,t,i):return f' b{0x2026604+q:x}=2 b{0x2026614+q:x}={t:x} b20297a4={i:x} '
if __name__=='__main__':
 jobs=[('cleaver',2,reset+' b202660a=2 '+kill(79,38,42)),('valor',state('stone'),act(57,42)+act(63,48)+act(69,42)+act(63,48)+a),('optic',state('blind'),act(57,31)),('rock',5,'clear '+reset+act(14,71)),('anvil',10,'clear '+reset+act(37,35)),('crest',state('town'),item(96)+deliver(7,2,96)+act(48,25)),('veil',state('knight'),deliver(4,1,95)+act(49,14)+a),('ghar',state('g4'),kill(78,74,11)),('war',state('warlord'),act(19,25)+a*2),('spell',5,'clear 50 14:8 20 14:100 80'),('inv',5,'clear 50 14:4 15 14:4 80'),('brain',state('town'),item(102)+deliver(1,4,102)+act(48,8)),('mushroom',state('town'),item(101)+deliver(1,2,101)+act(73,67)),('pot',state('town'),item(104)+deliver(1,5,104)+act(73,67)),('butch',2,reset+' b202660a=2 '+isolate(79)+tp(37,42)+weak(79)+' 15 260:1 150')]
 play(jobs)
