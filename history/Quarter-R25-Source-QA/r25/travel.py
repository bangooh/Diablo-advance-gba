from more import *
if __name__=='__main__':
 jobs=[('gate'+str(i),state('gate'),' 14:80 30 '*i+a+' ready 100') for i in range(1,4)]
 jobs+=[('inv'+str(i),5,'clear '+copy('staff2')+f' b20297a4={i:x} 40 14:8 20 14:10 40 14:1 60') for i in [95,96,97,98,99,101,102,104,105,106]]
 jobs+=[('g4',state('g3'),act(44,44)+act(73,11)+a*2),('ogden',state('town'),copy('snot')+act(48,25)),('pepin',state('town'),copy('aqua')+act(48,8))]
 play(jobs)
