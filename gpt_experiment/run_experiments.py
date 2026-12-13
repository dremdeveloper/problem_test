#!/usr/bin/env python3
"""Independent response collection; no automatic grading. Requires OpenAI SDK, API key and model access."""
import argparse, hashlib, json, os, time, urllib.request, urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COMMIT = '8beb9f6c412bf8d2aae726bf9674d6faf59c11fe'

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--model', required=True, help='Exact API model ID available to your account')
    p.add_argument('--variant', choices=['original','revised'], required=True)
    p.add_argument('--runs', type=int, default=10)
    p.add_argument('--problem', action='append', help='Optional folder name; repeatable')
    p.add_argument('--execute', action='store_true', help='Actually make paid API calls')
    p.add_argument('--max-output-tokens', type=int, default=12000)
    args = p.parse_args()
    if args.runs < 1: p.error('--runs must be positive')
    folders = sorted(d for d in ROOT.iterdir() if d.is_dir() and (d/'gpt_experiment'/'ai_experiment'/'prompt_patch.md').exists())
    if args.problem:
        invalid=set(args.problem)-{d.name for d in folders}
        if invalid:p.error('Unknown problem: '+', '.join(sorted(invalid)))
        folders=[d for d in folders if d.name in args.problem]
    print(f'{len(folders)} problems × {args.runs} = {len(folders)*args.runs} independent response requests (before resume).')
    if not args.execute: return
    if not os.environ.get('OPENAI_API_KEY'):p.error('Set OPENAI_API_KEY securely in your environment.')
    from openai import OpenAI
    client=OpenAI(max_retries=0)
    model_dir=args.model.replace('/','_').replace('\\','_').replace(':','_')
    for folder in folders:
        out=folder/'gpt_experiment'/'ai_experiment'/'independent_runs'/args.variant/model_dir
        out.mkdir(parents=True,exist_ok=True)
        prompt_file=out/'prompt.md'
        if prompt_file.exists():
            prompt=prompt_file.read_text(encoding='utf-8')
        else:
            url=f'https://raw.githubusercontent.com/dremdeveloper/problem_test/{COMMIT}/{urllib.parse.quote(folder.name)}/ai_experiment/prompt.md'
            with urllib.request.urlopen(url,timeout=30) as f: prompt=f.read().decode('utf-8')
            if args.variant=='revised':
                patch=(folder/'gpt_experiment'/'ai_experiment'/'prompt_patch.md').read_text(encoding='utf-8')
                if folder.name in {'11b_search_tree_estimate','11_nqueen_no_formula','02_quicksort_killer'}:
                    prompt=patch.split('\n\n',1)[-1]+'\n\nC 코드를 작성하고 검증 방법을 설명하세요. 실행하지 않은 결과는 실측값이라고 주장하지 마세요.'
                else:
                    prompt+='\n\n'+patch
            prompt_file.write_text(prompt,encoding='utf-8')
        digest=hashlib.sha256(prompt.encode()).hexdigest()
        for i in range(1,args.runs+1):
            path=out/f'run{i:02d}.json'
            if path.exists(): continue
            try:
                # No previous_response_id, conversation, or earlier answer: each request is separate.
                response=client.responses.create(model=args.model,input=prompt,max_output_tokens=args.max_output_tokens,store=False)
                result={'requested_model':args.model,'prompt_sha256':digest,'variant':args.variant,'status':response.status,'response':response.model_dump(mode='json'),'text':response.output_text}
                tmp=path.with_suffix('.tmp');tmp.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8');tmp.replace(path)
                print(folder.name,i,response.status,flush=True)
            except Exception as e:
                # Error is not an answer; keep separate for audit and resume.
                with (out/'errors.jsonl').open('a',encoding='utf-8') as f:f.write(json.dumps({'run':i,'timestamp':time.time(),'type':type(e).__name__,'message':str(e)},ensure_ascii=False)+'\n')
                print(folder.name,i,'ERROR',type(e).__name__,flush=True)
if __name__=='__main__':main()
