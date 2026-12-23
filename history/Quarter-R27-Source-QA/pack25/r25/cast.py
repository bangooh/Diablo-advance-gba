from quest import *
def go(i):
 b=run('spell'+str(i),5,'clear b203a0d7=1 w2028a44=7000 60 14:8 25 14:100 40 '+' 14:80 26 '*i+' 30 +s')
if __name__=='__main__':
 pool(go,range(16));scene(['spell'+str(i)for i in range(16)])
