# source clips -> voices/voices.pak + voices/CREDITS.md
import sys,wave,struct,subprocess,re,numpy as np
S=sys.argv[1]; OUT=sys.argv[2]; SR=24000
C="JACK HIT DODGE ANGRY HURT RISE GUN FLEE AIMED WOW LOOK CHEER WALK PHONE VEND BUY YANK COP CALL SHOUT SCREAM".split()
L="""856155 m JACK,HIT|What the fuck are you doing?!
863412 m JACK,HIT,ANGRY|What the fuck are you doing?
866629 m JACK,HIT,DODGE,ANGRY|Are you out of your fucking mind?!
810309 m JACK,HIT,LOOK|What the hell, man?
818973 m JACK,HIT|What the hell, man? Not cool!
866516 m JACK,HIT,ANGRY|Man, stop the fucking bullshit!
844740 m HIT,ANGRY|Can you fucking stop it?
801175 m JACK,DODGE,WOW,GUN|Holy shit!
801226 m JACK,DODGE,HIT,LOOK|What the--
801393 m DODGE,AIMED|Wh-wh-wait!
801214 m RISE,HIT,LOOK|Excuse me, what just happened?
818853 m LOOK,JACK,WOW|Wait, WHAT?!
818192 m LOOK|What's that?
818146 m HIT,JACK,SHOUT|Hey!
hey m HIT,JACK,SHOUT,CALL|HEY!
867418 m FLEE,JACK,SCREAM|NOOOO!
863407 m HIT,HURT|Can you stop it now?!
868646 m ANGRY,JACK|Fuck you! Fuck you! Fuck you!
863410 m ANGRY|Shut the fuck up, you little piece of shit!
856152 m ANGRY,HIT|Listen to me, you fucking hippie!
873713 m ANGRY|I will kill that motherfucker!
849235 m ANGRY|I will crush you!
844727 m ANGRY|Do you wanna die?
885886 m ANGRY|I am a fucking maniac!
866620 m ANGRY,HIT|Fuck it, man, call security if you want!
848611 m HURT,AIMED,FLEE,YANK|LEAVE ME ALONE!
863405 m HURT,RISE|My fucking hand!
885037 m HURT,FLEE|Help me! Help me!
87531 m FLEE,HURT,GUN|HELP! HELP!
885036 m RISE|Can you fucking help me?
856154 m RISE|I'm okay! I'm okay, people! I'm okay!
870408 m RISE|I just... I don't know why.
844741 m RISE|I'm done. Fucking done.
856158 m FLEE,GUN,AIMED|No no no no no, I'm leaving!
866582 m AIMED|I got no fucking money, man!
M_war_get_down m GUN|Get down!
F_war_get_down f GUN|Get down!
M_war_go_go_go m GUN,FLEE|Go, go, go!
F_war_go_go_go f GUN,FLEE|Go! Go! Go!
M_war_look_out m DODGE,GUN|Look out!
F_war_look_out f DODGE,GUN|Look out!
873712 m GUN|Hahaha! We're all gonna die!
402686 m WOW,LOOK|Oh my GOD!
70937 m WOW,LOOK,GUN|Oh my God!
387941 m WOW,LOOK|Oh my God.
856153 m LOOK|Hahaha! What the fuck is even that?!
848609 m CHEER,WOW|Wow!
848610 m CHEER,WOW|Wowww!
878416 m CHEER|Wow.
856148 m CHEER|That's cool!
818217 m CHEER|THAT'S how it's done.
810902 m CHEER|Touchdown!
818975 m CHEER,WALK|Whoa, you're really vibing!
818976 m WALK,CHEER|You have main character energy, man.
818149 m WALK|Yo.
862048 m WALK|Good morning!
867192 m WALK|Hey man, got any change?
873175 m WALK|Ah, it's so fucking hot out here.
866657 m WALK|Ugh, I'm so fucking drunk.
866628 m WALK|This is bullshit! Somebody stole my fucking cigarettes!
818968 m WALK|Sup, dude.
818970 m WALK|Wanna go grab some drinks?
871134 m WALK|Do you believe in God?
871137 m WALK|Are you alone?
863411 m WALK|You got any drugs?
863027 m WALK,PHONE|You need to stop the fucking cigarettes!
867417 m PHONE|You need to stop the fucking video games!
856156 m PHONE|That's my fucking TV, man!
870229 m WALK|All of this is fucking trash. I don't need any of this.
849224 m WALK|I like money.
867840 m PHONE|Don't fucking call me ever again!
863408 m PHONE|I don't really know what you mean.
866627 m BUY|I need a manager, right now!
866621 m BUY,WALK|Damn, this is bullshit! You can't get customer service down here!
867189 m VEND|Take your business elsewhere!
870402 m VEND|Goodbye!
217231 m COP|Freeze!
872170 m COP|Sir, you can not come here.
872776 m COP|Can I get your ID?
221545 m CALL|Eeeeh!
are_you_crazy f JACK,HIT,DODGE,ANGRY|Are you crazy?!
537816 f JACK,HIT,SHOUT,CALL|Hey! Hey, you!
788402 f JACK|Hey, where are you going?
female_shit_shit_shit f JACK,DODGE,GUN,RISE|Shit, shit, shit!
what_no_no_that_cant_happen f JACK,LOOK,AIMED|What? No, no, that can't happen!
441504 f HIT,ANGRY,AIMED|Please just get out of my face.
441505 f HIT,WALK|Um, I think not.
answer_me_1 f ANGRY|Answer me! Answer me!
not_so_fast f JACK,ANGRY|Not so fast!
87530 f YANK,JACK,ANGRY|Get out!
gotcha f YANK|Gotcha!
female_exasperated_yell f HIT,ANGRY,HURT|Aargh!
639864 f HIT,SHOUT|Hey!
343871 f WOW,RISE,HIT,LOOK|Oh my GOD!
635123 f WOW,CHEER,LOOK|Oh my God!
343872 f DODGE,GUN,FLEE,JACK|OH GOD!
241508 f DODGE,WOW|Oh, God!
343866 f HURT,DODGE|Oh God!
241568 f RISE,LOOK,WOW|Oh no.
241472 f HURT,RISE|Oh! Come ON!
242654 f DODGE,HURT,SCREAM|NO!!
343891 f JACK,HURT,FLEE,SCREAM|NOOO!
539276 f HURT,FLEE|Help! Help me!
529115 m HURT,FLEE|Help me!
457961 f FLEE,GUN,SCREAM|HEEELP!
please_help_somebody f FLEE,GUN 0-5.2|Oh my God! Help! Please! Somebody!
female_distressed_no_no_no f AIMED,FLEE,HURT 0-2.6|No, no, no...
come_on_lets_run f GUN,FLEE|Come on, let's run!
oooooooooo f CHEER,WOW|Ooooooh!
oh_alright f WALK,VEND|Oh, alright.
685737 f PHONE|Don't ever talk to me again. I don't want you in my life.
859822 m SCREAM|
848383 m SHOUT|
812302 m SHOUT|
female_hurt_grunts_groans_1 f SHOUT 0-0.66|
female_hurt_grunts_groans_1 f SHOUT 1.58-2.25|
female_hurt_grunts_groans_1 f SHOUT 3.2-3.66|
female_hurt_grunts_groans_1 f SHOUT 4.4-5.65|
female_hurt_grunts_groans_1 f SHOUT 8.8-9.8|
yell:3grunt1 m SHOUT|
yell:3grunt3 m SHOUT|
yell:3grunt4 m SHOUT|
yell:3grunt5 m SHOUT|
yell:2yell4 m SCREAM|
yell:3yell3 m SCREAM|
yell:yell6 m SCREAM|
yell:1yell3 m SCREAM|"""
def load(k):
    if k.startswith('yell:'):
        import glob; p=[f for f in glob.glob(S+'/voices/yell/**/*.wav',recursive=True) if re.search(r'[\\/]'+k[5:]+r'\.wav$',f)][0]
        b=subprocess.run(['ffmpeg','-v','error','-i',p,'-ac','1','-ar',str(SR),'-af','silenceremove=start_periods=1:start_threshold=-38dB,areverse,silenceremove=start_periods=1:start_threshold=-38dB,areverse,highpass=f=90','-f','s16le','-'],capture_output=True).stdout
        return np.frombuffer(b,np.int16).astype(np.float32)/32768
    w=wave.open(f'{S}/voices/wav/{k}.wav'); return np.frombuffer(w.readframes(w.getnframes()),np.int16).astype(np.float32)/32768
rec=[]; sec=0
for l in L.splitlines():
    head,text=l.split('|',1); p=head.split(); a=load(p[0])
    if len(p)>3: s,e=map(float,p[3].split('-')); a=a[int(s*SR):int(e*SR)]
    a=a-a.mean()
    # same loudness for all: level of the loud half of its 20 ms windows, then a soft ceiling
    n=480; r=np.array([np.sqrt((a[i:i+n]**2).mean()) for i in range(0,max(1,len(a)-n),n)]); lv=np.sqrt((np.sort(r)[len(r)//2:]**2).mean())
    a=a*(.22/max(lv,1e-4)); a=np.tanh(a*1.1)/1.0*.95
    f=min(len(a)//4,240); a[:f]*=np.linspace(0,1,f); f=min(len(a)//4,900); a[-f:]*=np.linspace(1,0,f)
    m=np.sign(a)*np.log1p(255*np.minimum(abs(a),1))/np.log(256); q=np.clip(np.round(m*127),-127,127).astype(np.int8).tobytes()
    mask=0
    for c in p[2].split(','): mask|=1<<C.index(c)
    t=text.encode(); rec.append(struct.pack('<IBBHI',mask,p[1]=='f',0,len(t),len(q))+t+q); sec+=len(a)/SR
open(OUT+'/voices.pak','wb').write(b'GWV1'+struct.pack('<II',len(rec),SR)+b''.join(rec))
print(len(rec),"clips",round(sec),"s",sum(map(len,rec))//1024,"KB")
for s in 'mf':
    print(s,{c:sum(1 for l in L.splitlines() if l.split()[1]==s and c in l.split('|')[0].split()[2].split(',')) for c in C})
