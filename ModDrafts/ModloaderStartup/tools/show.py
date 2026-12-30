import json,sys
R=[json.loads(l) for l in open(sys.argv[1] if len(sys.argv)>1 else 'runs.jsonl',encoding='utf-8-sig')]
for r in R:
    print(r['at'][11:19],'OK ' if r['ok'] else 'BAD',[(t,v['state'],v['loader'],v['modio'],v['b60'][6:8]+v['b60'][18:20],int(v['gate']),v['sdk'],v['jobs']) for t,v in r['rows']])
