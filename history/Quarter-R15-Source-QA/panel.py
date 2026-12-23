from metric import *
ids=[[0,1,21,34,123,213],[248,249,310,266,638,685],[761,798,796,759,791,795]]
def panel(tex,name):
 m=np.vstack([np.hstack([pal[tex[i].T] for i in row]) for row in ids])
 Image.fromarray(m).resize((768,960),0).save(name+'.png')
if __name__=='__main__':panel(tex,'before')
