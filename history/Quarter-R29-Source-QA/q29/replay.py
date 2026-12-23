from lab import *
run('r29town',None,Path('r32/start').read_text()+' 120 +s')
run('r29lake',2,tp(65,38)+' 50 16:1 90 ready 180 +s')
run('r29bones',6,'clear '+tp(8,8)+' 40 16:1 90 16:2 90 '+tp(30,69)+' 50 16:1 90 ready 180 +s')
