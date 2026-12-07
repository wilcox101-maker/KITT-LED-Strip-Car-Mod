  // Simulated device for the web UI simulator: stands in for the firmware's HTTP endpoints
  // (/cmd /state /config /leds /net /scan /netcfg /reboot) and mirrors firmware rev 5 effect logic.
  // Input switches: x_brk x_l x_r x_h x_p x_f (added by build.py; not part of the firmware page).
  (function(){
    var N=60, SPMIN=10, SPMAX=70;
    var DEF={brightness:128,scannerSpeed:28,eye:4,fade:60,trail:7,amb:36,brk:25,haz:220,fl:110,hold:800,deb:20,pot:1,dead:40,ma:3500};
    var TABLE=[
      ['eye','Scanner eye width (each side)','LEDs',1,10],['fade','Scanner trail fade per step','0-255',5,250],
      ['trail','Amber trail length','LEDs',1,20],['amb','Amber step time','ms',10,200],
      ['brk','Brake expansion step','ms',5,200],['haz','Hazard blink interval','ms',50,1000],
      ['fl','Police / 1st Resp flash interval','ms',30,1000],['hold','Turn signal hold-off','ms',300,2000],
      ['deb','Input debounce','ms',5,200],['pot','Speed pot enabled','on/off',0,1],
      ['dead','Pot deadband','counts',5,500],['ma','Strip power limit @ 5V','mA',500,10000]];
    var cfg=JSON.parse(JSON.stringify(DEF)), saved=JSON.parse(JSON.stringify(DEF));
    var dirty=false, src='pot', forceMode='NORMAL', activeMode='NORMAL', last='SCAN', first=true;
    var leds=[]; for(var i=0;i<N;i++) leds.push([0,0,0]);
    var sc={pos:30,dir:1,t:0}, am={pos:30,t:0}, bk={lvl:0,t:0}, fl={on:false,t:0};
    var lastHigh={l:-1e9,r:-1e9};
    function X(id){return document.getElementById(id).checked;}
    function clear(){for(var i=0;i<N;i++)leds[i]=[0,0,0];}
    function fill(a,b,c){for(var i=a;i<b;i++)leds[i]=c.slice();}
    function ins(now){
      var h=X('x_h'), l=X('x_l')||h, r=X('x_r')||h;
      if(l) lastHigh.l=now; if(r) lastHigh.r=now;
      var L=(now-lastHigh.l)<cfg.hold, R=(now-lastHigh.r)<cfg.hold;
      return {brk:X('x_brk'),lf:L,lr:L,rf:R,rr:R,gp7:X('x_p'),gp8:X('x_f')};
    }
    function select(now){
      var s=ins(now); var left=s.lf||s.lr, right=s.rf||s.rr, haz=s.lf&&s.lr&&s.rf&&s.rr;
      activeMode=s.gp7?'POLICE':s.gp8?'1stRESP':forceMode;
      if(s.brk) return 'BRAKE'; if(haz) return 'HAZARD'; if(left&&right) return 'BRAKE';
      if(left) return 'LEFT'; if(right) return 'RIGHT';
      if(activeMode==='POLICE') return 'POLICE'; if(activeMode==='1stRESP') return '1stRESP';
      return 'SCAN';
    }
    function frame(){
      var now=performance.now(), e=select(now), ent=first||e!==last;
      if(e!=='SCAN'||ent) clear();
      if(ent){ if(e==='BRAKE'){bk.lvl=0;bk.t=now;} else if(e==='LEFT'||e==='RIGHT'){am.pos=N/2;am.t=now;}
               else if(e==='HAZARD'||e==='POLICE'||e==='1stRESP'){fl.on=true;fl.t=now;} }
      if(e==='SCAN'){
        if(now-sc.t>=cfg.scannerSpeed){ sc.t=now; var k=(255-cfg.fade)/256;
          for(var i=0;i<N;i++) leds[i]=leds[i].map(function(v){return Math.floor(v*k);});
          sc.pos+=sc.dir; if(sc.pos>=N){sc.pos=N-1;sc.dir=-1;} else if(sc.pos<0){sc.pos=0;sc.dir=1;} }
        for(var i=-cfg.eye;i<=cfg.eye;i++){var x=sc.pos+i; if(x>=0&&x<N){var a=Math.abs(i),v=a===0?255:a===1?200:a===2?130:60; leds[x]=[Math.max(leds[x][0],v),0,0];}}
      } else if(e==='LEFT'||e==='RIGHT'){
        var d=e==='LEFT'?-1:1;
        if(now-am.t>=cfg.amb){am.t=now; am.pos+=d; if(d>0&&am.pos>=N)am.pos=N/2; if(d<0&&am.pos<0)am.pos=N/2;}
        for(var i=-cfg.trail;i<=0;i++){var x=am.pos+i*d; if(x>=0&&x<N){var v=Math.max(40,255-Math.abs(i)*30); leds[x]=[v,Math.floor(v/3),0];}}
      } else if(e==='BRAKE'){
        if(bk.lvl<N/2+3&&now-bk.t>=cfg.brk){bk.t=now;bk.lvl++;}
        var c=N/2, a0=Math.max(0,c-bk.lvl), a1=Math.min(N-1,c+bk.lvl); fill(a0,a1+1,[255,0,0]);
      } else {
        var iv=e==='HAZARD'?cfg.haz:cfg.fl; if(now-fl.t>=iv){fl.t=now;fl.on=!fl.on;}
        if(e==='HAZARD'){ if(fl.on) fill(0,N,[255,0,0]); }
        else if(e==='POLICE'){ var A=Math.floor(N/2); fill(0,A,fl.on?[255,0,0]:[0,0,255]); fill(A,N,fl.on?[0,0,255]:[255,0,0]); }
        else fill(0,N,fl.on?[255,0,0]:[255,255,255]);
      }
      last=e; first=false;
    }
    setInterval(frame,8);
    function status(){return 'Mode:'+forceMode+(activeMode!==forceMode?'(GPIO:'+activeMode+')':'')+' Act:'+last+' Bri:'+cfg.brightness+' Spd:'+cfg.scannerSpeed+'('+src+')'+(dirty?' *unsaved':'');}
    function isU(s){return /^\d{1,5}$/.test(s);}
    function clamp(v,a,b){return Math.max(a,Math.min(b,v));}
    function cmd(c){
      c=(c||'').trim().toLowerCase(); if(!c) return 'Empty command';
      if(c==='status') return status();
      if(c==='wifi') return 'Net:'+(netAct.ssid?'WiFi 192.168.1.87':'AP 192.168.42.1')+' Host:'+netAct.host;
      if(c==='config') return TABLE.map(function(t){return t[0]+'='+cfg[t[0]];}).join(' ');
      if(c==='save'){saved=JSON.parse(JSON.stringify(cfg)); dirty=false; return 'OK Saved';}
      if(c==='defaults'){cfg=JSON.parse(JSON.stringify(DEF)); src='set'; dirty=true; return 'OK Defaults loaded (send save to keep)';}
      var eq=c.indexOf('='); if(eq<1) return 'ERR Unknown command';
      var k=c.slice(0,eq).trim(), v=c.slice(eq+1).trim();
      if(k==='mode'){ var m=v.charAt(0);
        if(m==='n'){forceMode='NORMAL';return 'OK Mode=NORMAL';} if(m==='p'){forceMode='POLICE';return 'OK Mode=POLICE';}
        if(m==='f'){forceMode='1stRESP';return 'OK Mode=1stRESP';} return v?'ERR Unknown mode':'ERR Bad mode'; }
      if(k==='b'){ if(!isU(v)) return 'ERR Bad brightness (0-255)'; cfg.brightness=clamp(+v,0,255); dirty=true; return 'OK Brightness='+cfg.brightness; }
      if(k==='s'){ if(!isU(v)) return 'ERR Bad speed (10-70)'; cfg.scannerSpeed=clamp(+v,SPMIN,SPMAX); src='set'; dirty=true; return 'OK Speed='+cfg.scannerSpeed; }
      for(var i=0;i<TABLE.length;i++){ var t=TABLE[i]; if(k===t[0]){
        if(!isU(v)) return 'ERR Bad value for '+k+' ('+t[3]+'-'+t[4]+')';
        cfg[k]=clamp(+v,t[3],t[4]); dirty=true; return 'OK '+k+'='+cfg[k]; } }
      return 'ERR Unknown command';
    }
    function hex(n){return ('0'+n.toString(16).toUpperCase()).slice(-2);}
    function resp(body){return Promise.resolve({ok:true,text:function(){return Promise.resolve(body);},json:function(){return Promise.resolve(JSON.parse(body));}});}

    // ---- simulated network side ----
    var NDEF={ssid:'',wpass:'',apssid:'KnightRider-Front',appass:'knight123',host:'KnightRider-Front',otapass:'knightota',token:''};
    var net=JSON.parse(JSON.stringify(NDEF)), netAct=JSON.parse(JSON.stringify(NDEF)), netDirty=false;
    var bootT=performance.now(), rebootUntil=0, scanUntil=0, scanned=false;
    var FAKE=[{s:'Home-WiFi',r:-48,o:0},{s:'Home-WiFi-5G',r:-61,o:0},{s:'Garage-Ext',r:-70,o:0},{s:'Guest-Open',r:-79,o:1},{s:'Shop-AP',r:-86,o:0}];
    function needReboot(){return ['ssid','wpass','apssid','appass','host','otapass'].some(function(k){return net[k]!==netAct[k];});}
    function okSsid(s,e){return s.length?s.length<=32:e;}
    function okWpa(s,e){return s.length?(s.length>=8&&s.length<=63):e;}
    function okHost(s){return /^[A-Za-z0-9](?:[A-Za-z0-9-]{0,29}[A-Za-z0-9])?$/.test(s);}
    function okSec(s,e){return s.length?/^[A-Za-z0-9._-]{1,32}$/.test(s):e;}
    function vehActive(){var s=ins(performance.now()); return s.brk||s.lf||s.lr||s.rf||s.rr;}
    function reboot(){ if(vehActive()) return 'ERR Brake/turn input active - reboot refused';
      rebootUntil=performance.now()+4500; setTimeout(function(){netAct=JSON.parse(JSON.stringify(net)); bootT=performance.now();},4500); return 'OK Rebooting in 2 s'; }
    function tok(q){return !net.token||q.get('k')===net.token;}
    function netJson(){
      var sta=!!netAct.ssid, up=Math.floor((performance.now()-bootT)/1000);
      return JSON.stringify({mode:sta?'STA':'AP',ssid:sta?netAct.ssid:netAct.apssid,ip:sta?'192.168.1.87':'192.168.42.1',gw:sta?'192.168.1.1':'192.168.42.1',
        mask:'255.255.255.0',rssi:sta?-52:0,mac:'28:CD:C1:0A:3F:B2',host:netAct.host,ble:'advertising',up:up,heap:142336,
        cfg:{ssid:net.ssid,apssid:net.apssid,host:net.host,wpass:net.wpass?1:0,appass:1,otapass:1,token:net.token?1:0},
        dirty:netDirty?1:0,reboot:needReboot()?1:0,defaultPw:(netAct.appass==='knight123'||netAct.otapass==='knightota')?1:0});
    }
    function netCfg(q){
      var ssid=(q.has('ssid')?q.get('ssid'):net.ssid).trim(), wp=q.get('wpass')||'', ap=(q.has('apssid')?q.get('apssid'):net.apssid).trim(),
          app=q.get('appass')||'', host=(q.has('host')?q.get('host'):net.host).trim(), ota=q.get('otapass')||'', nt=q.has('newtoken'), t=(q.get('newtoken')||'').trim();
      if(!okSsid(ssid,true)) return 'ERR Wi-Fi name must be 0-32 characters';
      if(wp&&!okWpa(wp,false)) return 'ERR Wi-Fi password must be 8-63 characters';
      if(!okSsid(ap,false)) return 'ERR AP name must be 1-32 characters';
      if(app&&!okWpa(app,false)) return 'ERR AP password must be 8-63 characters';
      if(!okHost(host)) return 'ERR Hostname: 1-31 letters, digits or -';
      if(ota&&!okSec(ota,false)) return 'ERR OTA password: 1-32 of A-Z a-z 0-9 - _ .';
      if(nt&&!okSec(t,true)) return 'ERR API key: 0-32 of A-Z a-z 0-9 - _ .';
      var changed=ssid!==net.ssid; net.ssid=ssid;
      if(!ssid) net.wpass=''; else if(wp) net.wpass=wp; else if(changed) net.wpass='';
      net.apssid=ap; if(app) net.appass=app; net.host=host; if(ota) net.otapass=ota; if(nt) net.token=t;
      netDirty=false;
      if(q.get('action')==='savereboot'){ if(!needReboot()) return 'OK Saved (nothing needs a reboot)';
        return reboot().indexOf('OK')===0?'OK Saved - rebooting in 2 s':'OK Saved - reboot refused while brake/turn input is active'; }
      return needReboot()?'OK Saved - reboot to apply':'OK Saved';
    }

    window.fetch=function(url,opts){
      var u=new URL(url,'http://192.168.42.1'), p=u.pathname, post=opts&&opts.method==='POST';
      var q=post?new URLSearchParams(opts.body):u.searchParams;
      if(performance.now()<rebootUntil) return Promise.reject(new Error('offline'));
      if(p==='/net') return resp(netJson());
      if(p==='/netcfg') return resp(tok(q)?netCfg(q):'ERR Bad key');
      if(p==='/reboot') return resp(tok(q)?reboot():'ERR Bad key');
      if(p==='/scan'){
        if(post){ if(!tok(q)) return resp('ERR Bad key'); scanUntil=performance.now()+2200; scanned=true; return resp('{"state":"running"}'); }
        if(!scanned) return resp('{"state":"idle"}');
        if(performance.now()<scanUntil) return resp('{"state":"running"}');
        return resp(JSON.stringify({state:'done',nets:FAKE}));
      }
      if(p==='/cmd' && !tok(q)) return resp('ERR Bad key');
      if(p==='/cmd') return resp(cmd(u.searchParams.get('c')));
      if(p==='/status') return resp(status());
      if(p==='/leds') return resp(leds.map(function(c){return hex(c[0])+hex(c[1])+hex(c[2]);}).join(''));
      if(p==='/state'){ var s=ins(performance.now()); return resp(JSON.stringify({bri:cfg.brightness,spd:cfg.scannerSpeed,src:src,mode:forceMode,active:activeMode,act:last,dirty:dirty?1:0,
        in:{brk:+s.brk,lf:+s.lf,lr:+s.lr,rf:+s.rf,rr:+s.rr,gp7:+s.gp7,gp8:+s.gp8},txt:status()})); }
      if(p==='/config') return resp(JSON.stringify({board:'rp2040',leds:N,pin:14,chip:'WS2812B',order:'GRB',speedMin:SPMIN,speedMax:SPMAX,net:'AP 192.168.42.1',
        settings:TABLE.map(function(t){return {k:t[0],l:t[1],u:t[2],min:t[3],max:t[4],v:cfg[t[0]],d:DEF[t[0]]};})}));
      return resp('Not found');
    };
  })();
