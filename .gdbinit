set args -n1 -s1 -i200 -f log.txt
break oss.c:main
break oss.c:96
break oss.c:118

set breakpoint pending on
break user_process.c:main

