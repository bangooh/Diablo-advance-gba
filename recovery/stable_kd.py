"""Reproduce median selection and leaf order of the historical GNU build."""
import numpy as np
from scipy.spatial import cKDTree as Native

def split(ids, data, axis):
    key = lambda i: data[ids[i],axis]
    def swap(a,b):
        ids[a],ids[b]=ids[b],ids[a]
    left, right = 0,len(ids)
    mid = right//2
    while right-left>3:
        a,b,c=left+1,(left+right)//2,right-1
        if key(a)<key(b):
            p=b if key(b)<key(c) else (c if key(a)<key(c) else a)
        else:
            p=a if key(a)<key(c) else (c if key(b)<key(c) else b)
        swap(left,p)
        i,j=left+1,right-1
        while True:
            while key(i)<key(left):i+=1
            while key(left)<key(j):j-=1
            if i>=j:break
            swap(i,j)
            i+=1
            j-=1
        if i<=mid:left=i
        else:right=i
    ids[left:right]=sorted(ids[left:right],key=lambda k:data[k,axis])
    pivot=key(mid)
    i,j=0,mid-1
    while i<=j:
        if key(i)<pivot:i+=1
        elif key(j)>=pivot:j-=1
        else:
            swap(i,j)
            i+=1
            j-=1
    if i==0:
        pivot=min(data[k,axis] for k in ids)
        i,j=0,len(ids)-1
        while i<=j:
            if key(i)<=pivot:i+=1
            elif key(j)>pivot:j-=1
            else:
                swap(i,j)
                i+=1
                j-=1
    return i

def cKDTree(data):
    tree=Native(data)
    def visit(node, ids):
        if node.split_dim<0:
            assert sorted(node.indices)==sorted(ids)
            tree.indices[node.start_idx:node.end_idx]=ids
            return
        k=split(ids,tree.data,node.split_dim)
        assert k==node.lesser.children,(k,node.lesser.children)
        visit(node.lesser,ids[:k])
        visit(node.greater,ids[k:])
    visit(tree.tree,list(range(len(data))))
    return Query(tree)

class Query:
    def __init__(self,tree):
        self.tree=tree
        self.order=np.argsort(tree.indices)
    def query(self,points):
        t=self.tree
        dist,idx=t.query(points,k=min(5,t.n))
        if t.n==1:return dist,idx
        near=np.isclose(dist[...,0],dist[...,1],rtol=1e-12,atol=1e-12)
        first=idx[...,0].copy()
        if np.any(near):
            pts=points[near]
            ids=idx[near]
            d=np.square(t.data[ids]-pts[:,None,:]).sum(-1)
            first[near]=np.where(d==d.min(-1,keepdims=True),self.order[ids],t.n).argmin(-1)
            first[near]=ids[np.arange(len(pts)),first[near]]
        return dist[...,0],first
