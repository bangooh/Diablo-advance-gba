from story import *
p='tests/route0/s4'
b=step('deal',p,isolate(79)+act(35,40)+act(38,31)+a)
b=step('trade',state('deal'),act(35,40)+a)
b=step('afterdeal',state('trade'),'clear down '+a+'ready 100')
b=step('travel15',state('afterdeal'),''.join(' clear down 24 18:1 90 ready 100 @f%d '%i for i in range(6,16)))
print(props(b)[:2])
