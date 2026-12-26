import time,subprocess,json,resource
start=time.monotonic()
subprocess.run(['bash','render-engine/movies.sh'],check=True)
r=resource.getrusage(resource.RUSAGE_CHILDREN)
open('tests/usage.json','w').write(json.dumps({'duration_seconds':time.monotonic()-start,'user_seconds':r.ru_utime,'sys_seconds':r.ru_stime,'largest_process_kib':r.ru_maxrss},indent=2))
