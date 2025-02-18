Low Code ChatGPT

Agentic ChatGPT


# LOCAL deployment
```
python server.py
```

[![CI](https://github.com/MRYingLEE/ISeeNow.ai/actions/workflows/main.yml/badge.svg?branch=Datai.now)](https://github.com/MRYingLEE/ISeeNow.ai/actions/workflows/main.yml)

# Milestones:

## The xeus 

## Merge AgentsEngine failed
xeus-javascript kernel is loaded by importScripts, which does not support module mode. 
So any module can not be used in pre.js, post.js. Or a runtime error will happen:
```
SyntaxError: Cannot use import statement outside a module
    at qr.initialize (http://localhost:8000/extensions/@jupyterlite/xeus-extension/static/753.bbb6a37582ecee5bfe73.js?v=bbb6a37582ecee5bfe73:1:136710)
    at http://localhost:8000/extensions/@jupyterlite/xeus-extension/static/753.bbb6a37582ecee5bfe73.js?v=bbb6a37582ecee5bfe73:1:48247
```

So far, a solution to load scripts of PyodideRemoteKernel has not been found yet.
