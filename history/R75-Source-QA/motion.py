for r in [74,75]:
 for k in ['10','20','40','80']:
  rows=[l.split() for l in open(f't{r}-{k}') if l.startswith('F ')]
  moving=[i for i in range(1,len(rows)) if rows[i][2:4]!=rows[i-1][2:4]]
  print(r,k,moving[0],moving[-1],len(moving),round(59.7275*(len(moving)-1)/(moving[-1]-moving[0]),2))
