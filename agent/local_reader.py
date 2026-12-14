"""Share only immutable, developer-authored tokens across turns on the serial MLX worker.
No player text is ever part of a reused prompt or a disk cache.
"""
def generate_label(engine,task_key,setup,current,limit=24):
    from mlx_lm import generate
    from mlx_lm.models.cache import make_prompt_cache,can_trim_prompt_cache,trim_prompt_cache
    from mlx_lm.sample_utils import make_sampler
    if not hasattr(engine,'fixed_prompts'):engine.fixed_prompts={}
    def format_line(text):
        return engine.tok.apply_chat_template([*setup,dict(role='user',content=text)],tokenize=False,add_generation_prompt=True)
    def ids(text):
        bos=engine.tok.bos_token
        return engine.tok.encode(text,add_special_tokens=not (bos and text.startswith(bos)))
    line=ids(format_line(current))
    if task_key not in engine.fixed_prompts:
        # Trim to a confirmed common prefix, leaving two tokens for any boundary merges.
        static=ids(format_line('__END_OF_AUTHORED_ARGUMENT__').split('__END_OF_AUTHORED_ARGUMENT__')[0])[:-2]
        engine.fixed_prompts[task_key]=(static,make_prompt_cache(engine.model))
    static,cache=engine.fixed_prompts[task_key]
    use=bool(static) and line[:len(static)]==static and can_trim_prompt_cache(cache)
    prefix=cache[0].offset if use else 0
    if prefix not in (0,len(static)) or prefix>=len(line):use=False;prefix=0
    try:
        return generate(engine.model,engine.tok,prompt=line[prefix:],max_tokens=limit,
                        prompt_cache=cache if use else None,sampler=make_sampler(temp=0),verbose=False)
    finally:
        if use:
            spill=cache[0].offset-len(static)
            if spill<0 or trim_prompt_cache(cache,spill)!=spill:
                engine.fixed_prompts.pop(task_key,None)
