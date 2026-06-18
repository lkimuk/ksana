(function(){const u=document.createElement("link").relList;if(u&&u.supports&&u.supports("modulepreload"))return;for(const c of document.querySelectorAll('link[rel="modulepreload"]'))r(c);new MutationObserver(c=>{for(const m of c)if(m.type==="childList")for(const f of m.addedNodes)f.tagName==="LINK"&&f.rel==="modulepreload"&&r(f)}).observe(document,{childList:!0,subtree:!0});function a(c){const m={};return c.integrity&&(m.integrity=c.integrity),c.referrerPolicy&&(m.referrerPolicy=c.referrerPolicy),c.crossOrigin==="use-credentials"?m.credentials="include":c.crossOrigin==="anonymous"?m.credentials="omit":m.credentials="same-origin",m}function r(c){if(c.ep)return;c.ep=!0;const m=a(c);fetch(c.href,m)}})();function ur(l){return l&&l.__esModule&&Object.prototype.hasOwnProperty.call(l,"default")?l.default:l}var Ro={exports:{}},ga={};/**
 * @license React
 * react-jsx-runtime.production.js
 *
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */var Sh;function V_(){if(Sh)return ga;Sh=1;var l=Symbol.for("react.transitional.element"),u=Symbol.for("react.fragment");function a(r,c,m){var f=null;if(m!==void 0&&(f=""+m),c.key!==void 0&&(f=""+c.key),"key"in c){m={};for(var h in c)h!=="key"&&(m[h]=c[h])}else m=c;return c=m.ref,{$$typeof:l,type:r,key:f,ref:c!==void 0?c:null,props:m}}return ga.Fragment=u,ga.jsx=a,ga.jsxs=a,ga}var kh;function Y_(){return kh||(kh=1,Ro.exports=V_()),Ro.exports}var J=Y_(),wo={exports:{}},yn={};/**
 * @license React
 * react.production.js
 *
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */var Ah;function Q_(){if(Ah)return yn;Ah=1;var l=Symbol.for("react.transitional.element"),u=Symbol.for("react.portal"),a=Symbol.for("react.fragment"),r=Symbol.for("react.strict_mode"),c=Symbol.for("react.profiler"),m=Symbol.for("react.consumer"),f=Symbol.for("react.context"),h=Symbol.for("react.forward_ref"),p=Symbol.for("react.suspense"),d=Symbol.for("react.memo"),_=Symbol.for("react.lazy"),y=Symbol.for("react.activity"),E=Symbol.iterator;function b(k){return k===null||typeof k!="object"?null:(k=E&&k[E]||k["@@iterator"],typeof k=="function"?k:null)}var z={isMounted:function(){return!1},enqueueForceUpdate:function(){},enqueueReplaceState:function(){},enqueueSetState:function(){}},I=Object.assign,Y={};function O(k,X,x){this.props=k,this.context=X,this.refs=Y,this.updater=x||z}O.prototype.isReactComponent={},O.prototype.setState=function(k,X){if(typeof k!="object"&&typeof k!="function"&&k!=null)throw Error("takes an object of state variables to update or a function which returns an object of state variables.");this.updater.enqueueSetState(this,k,X,"setState")},O.prototype.forceUpdate=function(k){this.updater.enqueueForceUpdate(this,k,"forceUpdate")};function F(){}F.prototype=O.prototype;function q(k,X,x){this.props=k,this.context=X,this.refs=Y,this.updater=x||z}var on=q.prototype=new F;on.constructor=q,I(on,O.prototype),on.isPureReactComponent=!0;var mn=Array.isArray;function B(){}var D={H:null,A:null,T:null,S:null},K=Object.prototype.hasOwnProperty;function tn(k,X,x){var en=x.ref;return{$$typeof:l,type:k,key:X,ref:en!==void 0?en:null,props:x}}function w(k,X){return tn(k.type,X,k.props)}function nn(k){return typeof k=="object"&&k!==null&&k.$$typeof===l}function P(k){var X={"=":"=0",":":"=2"};return"$"+k.replace(/[=:]/g,function(x){return X[x]})}var un=/\/+/g;function ln(k,X){return typeof k=="object"&&k!==null&&k.key!=null?P(""+k.key):X.toString(36)}function W(k){switch(k.status){case"fulfilled":return k.value;case"rejected":throw k.reason;default:switch(typeof k.status=="string"?k.then(B,B):(k.status="pending",k.then(function(X){k.status==="pending"&&(k.status="fulfilled",k.value=X)},function(X){k.status==="pending"&&(k.status="rejected",k.reason=X)})),k.status){case"fulfilled":return k.value;case"rejected":throw k.reason}}throw k}function L(k,X,x,en,pn){var cn=typeof k;(cn==="undefined"||cn==="boolean")&&(k=null);var An=!1;if(k===null)An=!0;else switch(cn){case"bigint":case"string":case"number":An=!0;break;case"object":switch(k.$$typeof){case l:case u:An=!0;break;case _:return An=k._init,L(An(k._payload),X,x,en,pn)}}if(An)return pn=pn(k),An=en===""?"."+ln(k,0):en,mn(pn)?(x="",An!=null&&(x=An.replace(un,"$&/")+"/"),L(pn,X,x,"",function(He){return He})):pn!=null&&(nn(pn)&&(pn=w(pn,x+(pn.key==null||k&&k.key===pn.key?"":(""+pn.key).replace(un,"$&/")+"/")+An)),X.push(pn)),1;An=0;var Fn=en===""?".":en+":";if(mn(k))for(var Bn=0;Bn<k.length;Bn++)en=k[Bn],cn=Fn+ln(en,Bn),An+=L(en,X,x,cn,pn);else if(Bn=b(k),typeof Bn=="function")for(k=Bn.call(k),Bn=0;!(en=k.next()).done;)en=en.value,cn=Fn+ln(en,Bn++),An+=L(en,X,x,cn,pn);else if(cn==="object"){if(typeof k.then=="function")return L(W(k),X,x,en,pn);throw X=String(k),Error("Objects are not valid as a React child (found: "+(X==="[object Object]"?"object with keys {"+Object.keys(k).join(", ")+"}":X)+"). If you meant to render a collection of children, use an array instead.")}return An}function Q(k,X,x){if(k==null)return k;var en=[],pn=0;return L(k,en,"","",function(cn){return X.call(x,cn,pn++)}),en}function sn(k){if(k._status===-1){var X=k._result;X=X(),X.then(function(x){(k._status===0||k._status===-1)&&(k._status=1,k._result=x)},function(x){(k._status===0||k._status===-1)&&(k._status=2,k._result=x)}),k._status===-1&&(k._status=0,k._result=X)}if(k._status===1)return k._result.default;throw k._result}var En=typeof reportError=="function"?reportError:function(k){if(typeof window=="object"&&typeof window.ErrorEvent=="function"){var X=new window.ErrorEvent("error",{bubbles:!0,cancelable:!0,message:typeof k=="object"&&k!==null&&typeof k.message=="string"?String(k.message):String(k),error:k});if(!window.dispatchEvent(X))return}else if(typeof process=="object"&&typeof process.emit=="function"){process.emit("uncaughtException",k);return}console.error(k)},T={map:Q,forEach:function(k,X,x){Q(k,function(){X.apply(this,arguments)},x)},count:function(k){var X=0;return Q(k,function(){X++}),X},toArray:function(k){return Q(k,function(X){return X})||[]},only:function(k){if(!nn(k))throw Error("React.Children.only expected to receive a single React element child.");return k}};return yn.Activity=y,yn.Children=T,yn.Component=O,yn.Fragment=a,yn.Profiler=c,yn.PureComponent=q,yn.StrictMode=r,yn.Suspense=p,yn.__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE=D,yn.__COMPILER_RUNTIME={__proto__:null,c:function(k){return D.H.useMemoCache(k)}},yn.cache=function(k){return function(){return k.apply(null,arguments)}},yn.cacheSignal=function(){return null},yn.cloneElement=function(k,X,x){if(k==null)throw Error("The argument must be a React element, but you passed "+k+".");var en=I({},k.props),pn=k.key;if(X!=null)for(cn in X.key!==void 0&&(pn=""+X.key),X)!K.call(X,cn)||cn==="key"||cn==="__self"||cn==="__source"||cn==="ref"&&X.ref===void 0||(en[cn]=X[cn]);var cn=arguments.length-2;if(cn===1)en.children=x;else if(1<cn){for(var An=Array(cn),Fn=0;Fn<cn;Fn++)An[Fn]=arguments[Fn+2];en.children=An}return tn(k.type,pn,en)},yn.createContext=function(k){return k={$$typeof:f,_currentValue:k,_currentValue2:k,_threadCount:0,Provider:null,Consumer:null},k.Provider=k,k.Consumer={$$typeof:m,_context:k},k},yn.createElement=function(k,X,x){var en,pn={},cn=null;if(X!=null)for(en in X.key!==void 0&&(cn=""+X.key),X)K.call(X,en)&&en!=="key"&&en!=="__self"&&en!=="__source"&&(pn[en]=X[en]);var An=arguments.length-2;if(An===1)pn.children=x;else if(1<An){for(var Fn=Array(An),Bn=0;Bn<An;Bn++)Fn[Bn]=arguments[Bn+2];pn.children=Fn}if(k&&k.defaultProps)for(en in An=k.defaultProps,An)pn[en]===void 0&&(pn[en]=An[en]);return tn(k,cn,pn)},yn.createRef=function(){return{current:null}},yn.forwardRef=function(k){return{$$typeof:h,render:k}},yn.isValidElement=nn,yn.lazy=function(k){return{$$typeof:_,_payload:{_status:-1,_result:k},_init:sn}},yn.memo=function(k,X){return{$$typeof:d,type:k,compare:X===void 0?null:X}},yn.startTransition=function(k){var X=D.T,x={};D.T=x;try{var en=k(),pn=D.S;pn!==null&&pn(x,en),typeof en=="object"&&en!==null&&typeof en.then=="function"&&en.then(B,En)}catch(cn){En(cn)}finally{X!==null&&x.types!==null&&(X.types=x.types),D.T=X}},yn.unstable_useCacheRefresh=function(){return D.H.useCacheRefresh()},yn.use=function(k){return D.H.use(k)},yn.useActionState=function(k,X,x){return D.H.useActionState(k,X,x)},yn.useCallback=function(k,X){return D.H.useCallback(k,X)},yn.useContext=function(k){return D.H.useContext(k)},yn.useDebugValue=function(){},yn.useDeferredValue=function(k,X){return D.H.useDeferredValue(k,X)},yn.useEffect=function(k,X){return D.H.useEffect(k,X)},yn.useEffectEvent=function(k){return D.H.useEffectEvent(k)},yn.useId=function(){return D.H.useId()},yn.useImperativeHandle=function(k,X,x){return D.H.useImperativeHandle(k,X,x)},yn.useInsertionEffect=function(k,X){return D.H.useInsertionEffect(k,X)},yn.useLayoutEffect=function(k,X){return D.H.useLayoutEffect(k,X)},yn.useMemo=function(k,X){return D.H.useMemo(k,X)},yn.useOptimistic=function(k,X){return D.H.useOptimistic(k,X)},yn.useReducer=function(k,X,x){return D.H.useReducer(k,X,x)},yn.useRef=function(k){return D.H.useRef(k)},yn.useState=function(k){return D.H.useState(k)},yn.useSyncExternalStore=function(k,X,x){return D.H.useSyncExternalStore(k,X,x)},yn.useTransition=function(){return D.H.useTransition()},yn.version="19.2.4",yn}var zh;function sc(){return zh||(zh=1,wo.exports=Q_()),wo.exports}var he=sc();const F_=ur(he);var Co={exports:{}},ya={},No={exports:{}},Do={};/**
 * @license React
 * scheduler.production.js
 *
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */var Rh;function Z_(){return Rh||(Rh=1,(function(l){function u(L,Q){var sn=L.length;L.push(Q);n:for(;0<sn;){var En=sn-1>>>1,T=L[En];if(0<c(T,Q))L[En]=Q,L[sn]=T,sn=En;else break n}}function a(L){return L.length===0?null:L[0]}function r(L){if(L.length===0)return null;var Q=L[0],sn=L.pop();if(sn!==Q){L[0]=sn;n:for(var En=0,T=L.length,k=T>>>1;En<k;){var X=2*(En+1)-1,x=L[X],en=X+1,pn=L[en];if(0>c(x,sn))en<T&&0>c(pn,x)?(L[En]=pn,L[en]=sn,En=en):(L[En]=x,L[X]=sn,En=X);else if(en<T&&0>c(pn,sn))L[En]=pn,L[en]=sn,En=en;else break n}}return Q}function c(L,Q){var sn=L.sortIndex-Q.sortIndex;return sn!==0?sn:L.id-Q.id}if(l.unstable_now=void 0,typeof performance=="object"&&typeof performance.now=="function"){var m=performance;l.unstable_now=function(){return m.now()}}else{var f=Date,h=f.now();l.unstable_now=function(){return f.now()-h}}var p=[],d=[],_=1,y=null,E=3,b=!1,z=!1,I=!1,Y=!1,O=typeof setTimeout=="function"?setTimeout:null,F=typeof clearTimeout=="function"?clearTimeout:null,q=typeof setImmediate<"u"?setImmediate:null;function on(L){for(var Q=a(d);Q!==null;){if(Q.callback===null)r(d);else if(Q.startTime<=L)r(d),Q.sortIndex=Q.expirationTime,u(p,Q);else break;Q=a(d)}}function mn(L){if(I=!1,on(L),!z)if(a(p)!==null)z=!0,B||(B=!0,P());else{var Q=a(d);Q!==null&&W(mn,Q.startTime-L)}}var B=!1,D=-1,K=5,tn=-1;function w(){return Y?!0:!(l.unstable_now()-tn<K)}function nn(){if(Y=!1,B){var L=l.unstable_now();tn=L;var Q=!0;try{n:{z=!1,I&&(I=!1,F(D),D=-1),b=!0;var sn=E;try{e:{for(on(L),y=a(p);y!==null&&!(y.expirationTime>L&&w());){var En=y.callback;if(typeof En=="function"){y.callback=null,E=y.priorityLevel;var T=En(y.expirationTime<=L);if(L=l.unstable_now(),typeof T=="function"){y.callback=T,on(L),Q=!0;break e}y===a(p)&&r(p),on(L)}else r(p);y=a(p)}if(y!==null)Q=!0;else{var k=a(d);k!==null&&W(mn,k.startTime-L),Q=!1}}break n}finally{y=null,E=sn,b=!1}Q=void 0}}finally{Q?P():B=!1}}}var P;if(typeof q=="function")P=function(){q(nn)};else if(typeof MessageChannel<"u"){var un=new MessageChannel,ln=un.port2;un.port1.onmessage=nn,P=function(){ln.postMessage(null)}}else P=function(){O(nn,0)};function W(L,Q){D=O(function(){L(l.unstable_now())},Q)}l.unstable_IdlePriority=5,l.unstable_ImmediatePriority=1,l.unstable_LowPriority=4,l.unstable_NormalPriority=3,l.unstable_Profiling=null,l.unstable_UserBlockingPriority=2,l.unstable_cancelCallback=function(L){L.callback=null},l.unstable_forceFrameRate=function(L){0>L||125<L?console.error("forceFrameRate takes a positive int between 0 and 125, forcing frame rates higher than 125 fps is not supported"):K=0<L?Math.floor(1e3/L):5},l.unstable_getCurrentPriorityLevel=function(){return E},l.unstable_next=function(L){switch(E){case 1:case 2:case 3:var Q=3;break;default:Q=E}var sn=E;E=Q;try{return L()}finally{E=sn}},l.unstable_requestPaint=function(){Y=!0},l.unstable_runWithPriority=function(L,Q){switch(L){case 1:case 2:case 3:case 4:case 5:break;default:L=3}var sn=E;E=L;try{return Q()}finally{E=sn}},l.unstable_scheduleCallback=function(L,Q,sn){var En=l.unstable_now();switch(typeof sn=="object"&&sn!==null?(sn=sn.delay,sn=typeof sn=="number"&&0<sn?En+sn:En):sn=En,L){case 1:var T=-1;break;case 2:T=250;break;case 5:T=1073741823;break;case 4:T=1e4;break;default:T=5e3}return T=sn+T,L={id:_++,callback:Q,priorityLevel:L,startTime:sn,expirationTime:T,sortIndex:-1},sn>En?(L.sortIndex=sn,u(d,L),a(p)===null&&L===a(d)&&(I?(F(D),D=-1):I=!0,W(mn,sn-En))):(L.sortIndex=T,u(p,L),z||b||(z=!0,B||(B=!0,P()))),L},l.unstable_shouldYield=w,l.unstable_wrapCallback=function(L){var Q=E;return function(){var sn=E;E=Q;try{return L.apply(this,arguments)}finally{E=sn}}}})(Do)),Do}var wh;function K_(){return wh||(wh=1,No.exports=Z_()),No.exports}var Oo={exports:{}},de={};/**
 * @license React
 * react-dom.production.js
 *
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */var Ch;function J_(){if(Ch)return de;Ch=1;var l=sc();function u(p){var d="https://react.dev/errors/"+p;if(1<arguments.length){d+="?args[]="+encodeURIComponent(arguments[1]);for(var _=2;_<arguments.length;_++)d+="&args[]="+encodeURIComponent(arguments[_])}return"Minified React error #"+p+"; visit "+d+" for the full message or use the non-minified dev environment for full errors and additional helpful warnings."}function a(){}var r={d:{f:a,r:function(){throw Error(u(522))},D:a,C:a,L:a,m:a,X:a,S:a,M:a},p:0,findDOMNode:null},c=Symbol.for("react.portal");function m(p,d,_){var y=3<arguments.length&&arguments[3]!==void 0?arguments[3]:null;return{$$typeof:c,key:y==null?null:""+y,children:p,containerInfo:d,implementation:_}}var f=l.__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE;function h(p,d){if(p==="font")return"";if(typeof d=="string")return d==="use-credentials"?d:""}return de.__DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE=r,de.createPortal=function(p,d){var _=2<arguments.length&&arguments[2]!==void 0?arguments[2]:null;if(!d||d.nodeType!==1&&d.nodeType!==9&&d.nodeType!==11)throw Error(u(299));return m(p,d,null,_)},de.flushSync=function(p){var d=f.T,_=r.p;try{if(f.T=null,r.p=2,p)return p()}finally{f.T=d,r.p=_,r.d.f()}},de.preconnect=function(p,d){typeof p=="string"&&(d?(d=d.crossOrigin,d=typeof d=="string"?d==="use-credentials"?d:"":void 0):d=null,r.d.C(p,d))},de.prefetchDNS=function(p){typeof p=="string"&&r.d.D(p)},de.preinit=function(p,d){if(typeof p=="string"&&d&&typeof d.as=="string"){var _=d.as,y=h(_,d.crossOrigin),E=typeof d.integrity=="string"?d.integrity:void 0,b=typeof d.fetchPriority=="string"?d.fetchPriority:void 0;_==="style"?r.d.S(p,typeof d.precedence=="string"?d.precedence:void 0,{crossOrigin:y,integrity:E,fetchPriority:b}):_==="script"&&r.d.X(p,{crossOrigin:y,integrity:E,fetchPriority:b,nonce:typeof d.nonce=="string"?d.nonce:void 0})}},de.preinitModule=function(p,d){if(typeof p=="string")if(typeof d=="object"&&d!==null){if(d.as==null||d.as==="script"){var _=h(d.as,d.crossOrigin);r.d.M(p,{crossOrigin:_,integrity:typeof d.integrity=="string"?d.integrity:void 0,nonce:typeof d.nonce=="string"?d.nonce:void 0})}}else d==null&&r.d.M(p)},de.preload=function(p,d){if(typeof p=="string"&&typeof d=="object"&&d!==null&&typeof d.as=="string"){var _=d.as,y=h(_,d.crossOrigin);r.d.L(p,_,{crossOrigin:y,integrity:typeof d.integrity=="string"?d.integrity:void 0,nonce:typeof d.nonce=="string"?d.nonce:void 0,type:typeof d.type=="string"?d.type:void 0,fetchPriority:typeof d.fetchPriority=="string"?d.fetchPriority:void 0,referrerPolicy:typeof d.referrerPolicy=="string"?d.referrerPolicy:void 0,imageSrcSet:typeof d.imageSrcSet=="string"?d.imageSrcSet:void 0,imageSizes:typeof d.imageSizes=="string"?d.imageSizes:void 0,media:typeof d.media=="string"?d.media:void 0})}},de.preloadModule=function(p,d){if(typeof p=="string")if(d){var _=h(d.as,d.crossOrigin);r.d.m(p,{as:typeof d.as=="string"&&d.as!=="script"?d.as:void 0,crossOrigin:_,integrity:typeof d.integrity=="string"?d.integrity:void 0})}else r.d.m(p)},de.requestFormReset=function(p){r.d.r(p)},de.unstable_batchedUpdates=function(p,d){return p(d)},de.useFormState=function(p,d,_){return f.H.useFormState(p,d,_)},de.useFormStatus=function(){return f.H.useHostTransitionStatus()},de.version="19.2.4",de}var Nh;function W_(){if(Nh)return Oo.exports;Nh=1;function l(){if(!(typeof __REACT_DEVTOOLS_GLOBAL_HOOK__>"u"||typeof __REACT_DEVTOOLS_GLOBAL_HOOK__.checkDCE!="function"))try{__REACT_DEVTOOLS_GLOBAL_HOOK__.checkDCE(l)}catch(u){console.error(u)}}return l(),Oo.exports=J_(),Oo.exports}/**
 * @license React
 * react-dom-client.production.js
 *
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */var Dh;function $_(){if(Dh)return ya;Dh=1;var l=K_(),u=sc(),a=W_();function r(n){var e="https://react.dev/errors/"+n;if(1<arguments.length){e+="?args[]="+encodeURIComponent(arguments[1]);for(var t=2;t<arguments.length;t++)e+="&args[]="+encodeURIComponent(arguments[t])}return"Minified React error #"+n+"; visit "+e+" for the full message or use the non-minified dev environment for full errors and additional helpful warnings."}function c(n){return!(!n||n.nodeType!==1&&n.nodeType!==9&&n.nodeType!==11)}function m(n){var e=n,t=n;if(n.alternate)for(;e.return;)e=e.return;else{n=e;do e=n,(e.flags&4098)!==0&&(t=e.return),n=e.return;while(n)}return e.tag===3?t:null}function f(n){if(n.tag===13){var e=n.memoizedState;if(e===null&&(n=n.alternate,n!==null&&(e=n.memoizedState)),e!==null)return e.dehydrated}return null}function h(n){if(n.tag===31){var e=n.memoizedState;if(e===null&&(n=n.alternate,n!==null&&(e=n.memoizedState)),e!==null)return e.dehydrated}return null}function p(n){if(m(n)!==n)throw Error(r(188))}function d(n){var e=n.alternate;if(!e){if(e=m(n),e===null)throw Error(r(188));return e!==n?null:n}for(var t=n,i=e;;){var s=t.return;if(s===null)break;var o=s.alternate;if(o===null){if(i=s.return,i!==null){t=i;continue}break}if(s.child===o.child){for(o=s.child;o;){if(o===t)return p(s),n;if(o===i)return p(s),e;o=o.sibling}throw Error(r(188))}if(t.return!==i.return)t=s,i=o;else{for(var g=!1,v=s.child;v;){if(v===t){g=!0,t=s,i=o;break}if(v===i){g=!0,i=s,t=o;break}v=v.sibling}if(!g){for(v=o.child;v;){if(v===t){g=!0,t=o,i=s;break}if(v===i){g=!0,i=o,t=s;break}v=v.sibling}if(!g)throw Error(r(189))}}if(t.alternate!==i)throw Error(r(190))}if(t.tag!==3)throw Error(r(188));return t.stateNode.current===t?n:e}function _(n){var e=n.tag;if(e===5||e===26||e===27||e===6)return n;for(n=n.child;n!==null;){if(e=_(n),e!==null)return e;n=n.sibling}return null}var y=Object.assign,E=Symbol.for("react.element"),b=Symbol.for("react.transitional.element"),z=Symbol.for("react.portal"),I=Symbol.for("react.fragment"),Y=Symbol.for("react.strict_mode"),O=Symbol.for("react.profiler"),F=Symbol.for("react.consumer"),q=Symbol.for("react.context"),on=Symbol.for("react.forward_ref"),mn=Symbol.for("react.suspense"),B=Symbol.for("react.suspense_list"),D=Symbol.for("react.memo"),K=Symbol.for("react.lazy"),tn=Symbol.for("react.activity"),w=Symbol.for("react.memo_cache_sentinel"),nn=Symbol.iterator;function P(n){return n===null||typeof n!="object"?null:(n=nn&&n[nn]||n["@@iterator"],typeof n=="function"?n:null)}var un=Symbol.for("react.client.reference");function ln(n){if(n==null)return null;if(typeof n=="function")return n.$$typeof===un?null:n.displayName||n.name||null;if(typeof n=="string")return n;switch(n){case I:return"Fragment";case O:return"Profiler";case Y:return"StrictMode";case mn:return"Suspense";case B:return"SuspenseList";case tn:return"Activity"}if(typeof n=="object")switch(n.$$typeof){case z:return"Portal";case q:return n.displayName||"Context";case F:return(n._context.displayName||"Context")+".Consumer";case on:var e=n.render;return n=n.displayName,n||(n=e.displayName||e.name||"",n=n!==""?"ForwardRef("+n+")":"ForwardRef"),n;case D:return e=n.displayName||null,e!==null?e:ln(n.type)||"Memo";case K:e=n._payload,n=n._init;try{return ln(n(e))}catch{}}return null}var W=Array.isArray,L=u.__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE,Q=a.__DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE,sn={pending:!1,data:null,method:null,action:null},En=[],T=-1;function k(n){return{current:n}}function X(n){0>T||(n.current=En[T],En[T]=null,T--)}function x(n,e){T++,En[T]=n.current,n.current=e}var en=k(null),pn=k(null),cn=k(null),An=k(null);function Fn(n,e){switch(x(cn,e),x(pn,n),x(en,null),e.nodeType){case 9:case 11:n=(n=e.documentElement)&&(n=n.namespaceURI)?Fd(n):0;break;default:if(n=e.tagName,e=e.namespaceURI)e=Fd(e),n=Zd(e,n);else switch(n){case"svg":n=1;break;case"math":n=2;break;default:n=0}}X(en),x(en,n)}function Bn(){X(en),X(pn),X(cn)}function He(n){n.memoizedState!==null&&x(An,n);var e=en.current,t=Zd(e,n.type);e!==t&&(x(pn,n),x(en,t))}function ct(n){pn.current===n&&(X(en),X(pn)),An.current===n&&(X(An),ma._currentValue=sn)}var Ti,Da;function ft(n){if(Ti===void 0)try{throw Error()}catch(t){var e=t.stack.trim().match(/\n( *(at )?)/);Ti=e&&e[1]||"",Da=-1<t.stack.indexOf(`
    at`)?" (<anonymous>)":-1<t.stack.indexOf("@")?"@unknown:0:0":""}return`
`+Ti+n+Da}var Al=!1;function zl(n,e){if(!n||Al)return"";Al=!0;var t=Error.prepareStackTrace;Error.prepareStackTrace=void 0;try{var i={DetermineComponentFrameRoot:function(){try{if(e){var V=function(){throw Error()};if(Object.defineProperty(V.prototype,"props",{set:function(){throw Error()}}),typeof Reflect=="object"&&Reflect.construct){try{Reflect.construct(V,[])}catch(U){var M=U}Reflect.construct(n,[],V)}else{try{V.call()}catch(U){M=U}n.call(V.prototype)}}else{try{throw Error()}catch(U){M=U}(V=n())&&typeof V.catch=="function"&&V.catch(function(){})}}catch(U){if(U&&M&&typeof U.stack=="string")return[U.stack,M.stack]}return[null,null]}};i.DetermineComponentFrameRoot.displayName="DetermineComponentFrameRoot";var s=Object.getOwnPropertyDescriptor(i.DetermineComponentFrameRoot,"name");s&&s.configurable&&Object.defineProperty(i.DetermineComponentFrameRoot,"name",{value:"DetermineComponentFrameRoot"});var o=i.DetermineComponentFrameRoot(),g=o[0],v=o[1];if(g&&v){var S=g.split(`
`),N=v.split(`
`);for(s=i=0;i<S.length&&!S[i].includes("DetermineComponentFrameRoot");)i++;for(;s<N.length&&!N[s].includes("DetermineComponentFrameRoot");)s++;if(i===S.length||s===N.length)for(i=S.length-1,s=N.length-1;1<=i&&0<=s&&S[i]!==N[s];)s--;for(;1<=i&&0<=s;i--,s--)if(S[i]!==N[s]){if(i!==1||s!==1)do if(i--,s--,0>s||S[i]!==N[s]){var G=`
`+S[i].replace(" at new "," at ");return n.displayName&&G.includes("<anonymous>")&&(G=G.replace("<anonymous>",n.displayName)),G}while(1<=i&&0<=s);break}}}finally{Al=!1,Error.prepareStackTrace=t}return(t=n?n.displayName||n.name:"")?ft(t):""}function Oa(n,e){switch(n.tag){case 26:case 27:case 5:return ft(n.type);case 16:return ft("Lazy");case 13:return n.child!==e&&e!==null?ft("Suspense Fallback"):ft("Suspense");case 19:return ft("SuspenseList");case 0:case 15:return zl(n.type,!1);case 11:return zl(n.type.render,!1);case 1:return zl(n.type,!0);case 31:return ft("Activity");default:return""}}function Ma(n){try{var e="",t=null;do e+=Oa(n,t),t=n,n=n.return;while(n);return e}catch(i){return`
Error generating stack: `+i.message+`
`+i.stack}}var Rl=Object.prototype.hasOwnProperty,wl=l.unstable_scheduleCallback,Si=l.unstable_cancelCallback,mr=l.unstable_shouldYield,dr=l.unstable_requestPaint,ye=l.unstable_now,hr=l.unstable_getCurrentPriorityLevel,H=l.unstable_ImmediatePriority,$=l.unstable_UserBlockingPriority,gn=l.unstable_NormalPriority,xn=l.unstable_LowPriority,Mn=l.unstable_IdlePriority,Ne=l.log,mt=l.unstable_setDisableYieldValue,_e=null,ie=null;function Ee(n){if(typeof Ne=="function"&&mt(n),ie&&typeof ie.setStrictMode=="function")try{ie.setStrictMode(_e,n)}catch{}}var Hn=Math.clz32?Math.clz32:Cg,Dt=Math.log,Pe=Math.LN2;function Cg(n){return n>>>=0,n===0?32:31-(Dt(n)/Pe|0)|0}var La=256,Ua=262144,Ba=4194304;function al(n){var e=n&42;if(e!==0)return e;switch(n&-n){case 1:return 1;case 2:return 2;case 4:return 4;case 8:return 8;case 16:return 16;case 32:return 32;case 64:return 64;case 128:return 128;case 256:case 512:case 1024:case 2048:case 4096:case 8192:case 16384:case 32768:case 65536:case 131072:return n&261888;case 262144:case 524288:case 1048576:case 2097152:return n&3932160;case 4194304:case 8388608:case 16777216:case 33554432:return n&62914560;case 67108864:return 67108864;case 134217728:return 134217728;case 268435456:return 268435456;case 536870912:return 536870912;case 1073741824:return 0;default:return n}}function Ga(n,e,t){var i=n.pendingLanes;if(i===0)return 0;var s=0,o=n.suspendedLanes,g=n.pingedLanes;n=n.warmLanes;var v=i&134217727;return v!==0?(i=v&~o,i!==0?s=al(i):(g&=v,g!==0?s=al(g):t||(t=v&~n,t!==0&&(s=al(t))))):(v=i&~o,v!==0?s=al(v):g!==0?s=al(g):t||(t=i&~n,t!==0&&(s=al(t)))),s===0?0:e!==0&&e!==s&&(e&o)===0&&(o=s&-s,t=e&-e,o>=t||o===32&&(t&4194048)!==0)?e:s}function ki(n,e){return(n.pendingLanes&~(n.suspendedLanes&~n.pingedLanes)&e)===0}function Ng(n,e){switch(n){case 1:case 2:case 4:case 8:case 64:return e+250;case 16:case 32:case 128:case 256:case 512:case 1024:case 2048:case 4096:case 8192:case 16384:case 32768:case 65536:case 131072:case 262144:case 524288:case 1048576:case 2097152:return e+5e3;case 4194304:case 8388608:case 16777216:case 33554432:return-1;case 67108864:case 134217728:case 268435456:case 536870912:case 1073741824:return-1;default:return-1}}function zc(){var n=Ba;return Ba<<=1,(Ba&62914560)===0&&(Ba=4194304),n}function pr(n){for(var e=[],t=0;31>t;t++)e.push(n);return e}function Ai(n,e){n.pendingLanes|=e,e!==268435456&&(n.suspendedLanes=0,n.pingedLanes=0,n.warmLanes=0)}function Dg(n,e,t,i,s,o){var g=n.pendingLanes;n.pendingLanes=t,n.suspendedLanes=0,n.pingedLanes=0,n.warmLanes=0,n.expiredLanes&=t,n.entangledLanes&=t,n.errorRecoveryDisabledLanes&=t,n.shellSuspendCounter=0;var v=n.entanglements,S=n.expirationTimes,N=n.hiddenUpdates;for(t=g&~t;0<t;){var G=31-Hn(t),V=1<<G;v[G]=0,S[G]=-1;var M=N[G];if(M!==null)for(N[G]=null,G=0;G<M.length;G++){var U=M[G];U!==null&&(U.lane&=-536870913)}t&=~V}i!==0&&Rc(n,i,0),o!==0&&s===0&&n.tag!==0&&(n.suspendedLanes|=o&~(g&~e))}function Rc(n,e,t){n.pendingLanes|=e,n.suspendedLanes&=~e;var i=31-Hn(e);n.entangledLanes|=e,n.entanglements[i]=n.entanglements[i]|1073741824|t&261930}function wc(n,e){var t=n.entangledLanes|=e;for(n=n.entanglements;t;){var i=31-Hn(t),s=1<<i;s&e|n[i]&e&&(n[i]|=e),t&=~s}}function Cc(n,e){var t=e&-e;return t=(t&42)!==0?1:gr(t),(t&(n.suspendedLanes|e))!==0?0:t}function gr(n){switch(n){case 2:n=1;break;case 8:n=4;break;case 32:n=16;break;case 256:case 512:case 1024:case 2048:case 4096:case 8192:case 16384:case 32768:case 65536:case 131072:case 262144:case 524288:case 1048576:case 2097152:case 4194304:case 8388608:case 16777216:case 33554432:n=128;break;case 268435456:n=134217728;break;default:n=0}return n}function yr(n){return n&=-n,2<n?8<n?(n&134217727)!==0?32:268435456:8:2}function Nc(){var n=Q.p;return n!==0?n:(n=window.event,n===void 0?32:yh(n.type))}function Dc(n,e){var t=Q.p;try{return Q.p=n,e()}finally{Q.p=t}}var Ot=Math.random().toString(36).slice(2),se="__reactFiber$"+Ot,xe="__reactProps$"+Ot,Cl="__reactContainer$"+Ot,_r="__reactEvents$"+Ot,Og="__reactListeners$"+Ot,Mg="__reactHandles$"+Ot,Oc="__reactResources$"+Ot,zi="__reactMarker$"+Ot;function vr(n){delete n[se],delete n[xe],delete n[_r],delete n[Og],delete n[Mg]}function Nl(n){var e=n[se];if(e)return e;for(var t=n.parentNode;t;){if(e=t[Cl]||t[se]){if(t=e.alternate,e.child!==null||t!==null&&t.child!==null)for(n=eh(n);n!==null;){if(t=n[se])return t;n=eh(n)}return e}n=t,t=n.parentNode}return null}function Dl(n){if(n=n[se]||n[Cl]){var e=n.tag;if(e===5||e===6||e===13||e===31||e===26||e===27||e===3)return n}return null}function Ri(n){var e=n.tag;if(e===5||e===26||e===27||e===6)return n.stateNode;throw Error(r(33))}function Ol(n){var e=n[Oc];return e||(e=n[Oc]={hoistableStyles:new Map,hoistableScripts:new Map}),e}function ue(n){n[zi]=!0}var Mc=new Set,Lc={};function ul(n,e){Ml(n,e),Ml(n+"Capture",e)}function Ml(n,e){for(Lc[n]=e,n=0;n<e.length;n++)Mc.add(e[n])}var Lg=RegExp("^[:A-Z_a-z\\u00C0-\\u00D6\\u00D8-\\u00F6\\u00F8-\\u02FF\\u0370-\\u037D\\u037F-\\u1FFF\\u200C-\\u200D\\u2070-\\u218F\\u2C00-\\u2FEF\\u3001-\\uD7FF\\uF900-\\uFDCF\\uFDF0-\\uFFFD][:A-Z_a-z\\u00C0-\\u00D6\\u00D8-\\u00F6\\u00F8-\\u02FF\\u0370-\\u037D\\u037F-\\u1FFF\\u200C-\\u200D\\u2070-\\u218F\\u2C00-\\u2FEF\\u3001-\\uD7FF\\uF900-\\uFDCF\\uFDF0-\\uFFFD\\-.0-9\\u00B7\\u0300-\\u036F\\u203F-\\u2040]*$"),Uc={},Bc={};function Ug(n){return Rl.call(Bc,n)?!0:Rl.call(Uc,n)?!1:Lg.test(n)?Bc[n]=!0:(Uc[n]=!0,!1)}function Ia(n,e,t){if(Ug(e))if(t===null)n.removeAttribute(e);else{switch(typeof t){case"undefined":case"function":case"symbol":n.removeAttribute(e);return;case"boolean":var i=e.toLowerCase().slice(0,5);if(i!=="data-"&&i!=="aria-"){n.removeAttribute(e);return}}n.setAttribute(e,""+t)}}function Xa(n,e,t){if(t===null)n.removeAttribute(e);else{switch(typeof t){case"undefined":case"function":case"symbol":case"boolean":n.removeAttribute(e);return}n.setAttribute(e,""+t)}}function dt(n,e,t,i){if(i===null)n.removeAttribute(t);else{switch(typeof i){case"undefined":case"function":case"symbol":case"boolean":n.removeAttribute(t);return}n.setAttributeNS(e,t,""+i)}}function je(n){switch(typeof n){case"bigint":case"boolean":case"number":case"string":case"undefined":return n;case"object":return n;default:return""}}function Gc(n){var e=n.type;return(n=n.nodeName)&&n.toLowerCase()==="input"&&(e==="checkbox"||e==="radio")}function Bg(n,e,t){var i=Object.getOwnPropertyDescriptor(n.constructor.prototype,e);if(!n.hasOwnProperty(e)&&typeof i<"u"&&typeof i.get=="function"&&typeof i.set=="function"){var s=i.get,o=i.set;return Object.defineProperty(n,e,{configurable:!0,get:function(){return s.call(this)},set:function(g){t=""+g,o.call(this,g)}}),Object.defineProperty(n,e,{enumerable:i.enumerable}),{getValue:function(){return t},setValue:function(g){t=""+g},stopTracking:function(){n._valueTracker=null,delete n[e]}}}}function br(n){if(!n._valueTracker){var e=Gc(n)?"checked":"value";n._valueTracker=Bg(n,e,""+n[e])}}function Ic(n){if(!n)return!1;var e=n._valueTracker;if(!e)return!0;var t=e.getValue(),i="";return n&&(i=Gc(n)?n.checked?"true":"false":n.value),n=i,n!==t?(e.setValue(n),!0):!1}function Ha(n){if(n=n||(typeof document<"u"?document:void 0),typeof n>"u")return null;try{return n.activeElement||n.body}catch{return n.body}}var Gg=/[\n"\\]/g;function qe(n){return n.replace(Gg,function(e){return"\\"+e.charCodeAt(0).toString(16)+" "})}function Er(n,e,t,i,s,o,g,v){n.name="",g!=null&&typeof g!="function"&&typeof g!="symbol"&&typeof g!="boolean"?n.type=g:n.removeAttribute("type"),e!=null?g==="number"?(e===0&&n.value===""||n.value!=e)&&(n.value=""+je(e)):n.value!==""+je(e)&&(n.value=""+je(e)):g!=="submit"&&g!=="reset"||n.removeAttribute("value"),e!=null?xr(n,g,je(e)):t!=null?xr(n,g,je(t)):i!=null&&n.removeAttribute("value"),s==null&&o!=null&&(n.defaultChecked=!!o),s!=null&&(n.checked=s&&typeof s!="function"&&typeof s!="symbol"),v!=null&&typeof v!="function"&&typeof v!="symbol"&&typeof v!="boolean"?n.name=""+je(v):n.removeAttribute("name")}function Xc(n,e,t,i,s,o,g,v){if(o!=null&&typeof o!="function"&&typeof o!="symbol"&&typeof o!="boolean"&&(n.type=o),e!=null||t!=null){if(!(o!=="submit"&&o!=="reset"||e!=null)){br(n);return}t=t!=null?""+je(t):"",e=e!=null?""+je(e):t,v||e===n.value||(n.value=e),n.defaultValue=e}i=i??s,i=typeof i!="function"&&typeof i!="symbol"&&!!i,n.checked=v?n.checked:!!i,n.defaultChecked=!!i,g!=null&&typeof g!="function"&&typeof g!="symbol"&&typeof g!="boolean"&&(n.name=g),br(n)}function xr(n,e,t){e==="number"&&Ha(n.ownerDocument)===n||n.defaultValue===""+t||(n.defaultValue=""+t)}function Ll(n,e,t,i){if(n=n.options,e){e={};for(var s=0;s<t.length;s++)e["$"+t[s]]=!0;for(t=0;t<n.length;t++)s=e.hasOwnProperty("$"+n[t].value),n[t].selected!==s&&(n[t].selected=s),s&&i&&(n[t].defaultSelected=!0)}else{for(t=""+je(t),e=null,s=0;s<n.length;s++){if(n[s].value===t){n[s].selected=!0,i&&(n[s].defaultSelected=!0);return}e!==null||n[s].disabled||(e=n[s])}e!==null&&(e.selected=!0)}}function Hc(n,e,t){if(e!=null&&(e=""+je(e),e!==n.value&&(n.value=e),t==null)){n.defaultValue!==e&&(n.defaultValue=e);return}n.defaultValue=t!=null?""+je(t):""}function jc(n,e,t,i){if(e==null){if(i!=null){if(t!=null)throw Error(r(92));if(W(i)){if(1<i.length)throw Error(r(93));i=i[0]}t=i}t==null&&(t=""),e=t}t=je(e),n.defaultValue=t,i=n.textContent,i===t&&i!==""&&i!==null&&(n.value=i),br(n)}function Ul(n,e){if(e){var t=n.firstChild;if(t&&t===n.lastChild&&t.nodeType===3){t.nodeValue=e;return}}n.textContent=e}var Ig=new Set("animationIterationCount aspectRatio borderImageOutset borderImageSlice borderImageWidth boxFlex boxFlexGroup boxOrdinalGroup columnCount columns flex flexGrow flexPositive flexShrink flexNegative flexOrder gridArea gridRow gridRowEnd gridRowSpan gridRowStart gridColumn gridColumnEnd gridColumnSpan gridColumnStart fontWeight lineClamp lineHeight opacity order orphans scale tabSize widows zIndex zoom fillOpacity floodOpacity stopOpacity strokeDasharray strokeDashoffset strokeMiterlimit strokeOpacity strokeWidth MozAnimationIterationCount MozBoxFlex MozBoxFlexGroup MozLineClamp msAnimationIterationCount msFlex msZoom msFlexGrow msFlexNegative msFlexOrder msFlexPositive msFlexShrink msGridColumn msGridColumnSpan msGridRow msGridRowSpan WebkitAnimationIterationCount WebkitBoxFlex WebKitBoxFlexGroup WebkitBoxOrdinalGroup WebkitColumnCount WebkitColumns WebkitFlex WebkitFlexGrow WebkitFlexPositive WebkitFlexShrink WebkitLineClamp".split(" "));function qc(n,e,t){var i=e.indexOf("--")===0;t==null||typeof t=="boolean"||t===""?i?n.setProperty(e,""):e==="float"?n.cssFloat="":n[e]="":i?n.setProperty(e,t):typeof t!="number"||t===0||Ig.has(e)?e==="float"?n.cssFloat=t:n[e]=(""+t).trim():n[e]=t+"px"}function Vc(n,e,t){if(e!=null&&typeof e!="object")throw Error(r(62));if(n=n.style,t!=null){for(var i in t)!t.hasOwnProperty(i)||e!=null&&e.hasOwnProperty(i)||(i.indexOf("--")===0?n.setProperty(i,""):i==="float"?n.cssFloat="":n[i]="");for(var s in e)i=e[s],e.hasOwnProperty(s)&&t[s]!==i&&qc(n,s,i)}else for(var o in e)e.hasOwnProperty(o)&&qc(n,o,e[o])}function Tr(n){if(n.indexOf("-")===-1)return!1;switch(n){case"annotation-xml":case"color-profile":case"font-face":case"font-face-src":case"font-face-uri":case"font-face-format":case"font-face-name":case"missing-glyph":return!1;default:return!0}}var Xg=new Map([["acceptCharset","accept-charset"],["htmlFor","for"],["httpEquiv","http-equiv"],["crossOrigin","crossorigin"],["accentHeight","accent-height"],["alignmentBaseline","alignment-baseline"],["arabicForm","arabic-form"],["baselineShift","baseline-shift"],["capHeight","cap-height"],["clipPath","clip-path"],["clipRule","clip-rule"],["colorInterpolation","color-interpolation"],["colorInterpolationFilters","color-interpolation-filters"],["colorProfile","color-profile"],["colorRendering","color-rendering"],["dominantBaseline","dominant-baseline"],["enableBackground","enable-background"],["fillOpacity","fill-opacity"],["fillRule","fill-rule"],["floodColor","flood-color"],["floodOpacity","flood-opacity"],["fontFamily","font-family"],["fontSize","font-size"],["fontSizeAdjust","font-size-adjust"],["fontStretch","font-stretch"],["fontStyle","font-style"],["fontVariant","font-variant"],["fontWeight","font-weight"],["glyphName","glyph-name"],["glyphOrientationHorizontal","glyph-orientation-horizontal"],["glyphOrientationVertical","glyph-orientation-vertical"],["horizAdvX","horiz-adv-x"],["horizOriginX","horiz-origin-x"],["imageRendering","image-rendering"],["letterSpacing","letter-spacing"],["lightingColor","lighting-color"],["markerEnd","marker-end"],["markerMid","marker-mid"],["markerStart","marker-start"],["overlinePosition","overline-position"],["overlineThickness","overline-thickness"],["paintOrder","paint-order"],["panose-1","panose-1"],["pointerEvents","pointer-events"],["renderingIntent","rendering-intent"],["shapeRendering","shape-rendering"],["stopColor","stop-color"],["stopOpacity","stop-opacity"],["strikethroughPosition","strikethrough-position"],["strikethroughThickness","strikethrough-thickness"],["strokeDasharray","stroke-dasharray"],["strokeDashoffset","stroke-dashoffset"],["strokeLinecap","stroke-linecap"],["strokeLinejoin","stroke-linejoin"],["strokeMiterlimit","stroke-miterlimit"],["strokeOpacity","stroke-opacity"],["strokeWidth","stroke-width"],["textAnchor","text-anchor"],["textDecoration","text-decoration"],["textRendering","text-rendering"],["transformOrigin","transform-origin"],["underlinePosition","underline-position"],["underlineThickness","underline-thickness"],["unicodeBidi","unicode-bidi"],["unicodeRange","unicode-range"],["unitsPerEm","units-per-em"],["vAlphabetic","v-alphabetic"],["vHanging","v-hanging"],["vIdeographic","v-ideographic"],["vMathematical","v-mathematical"],["vectorEffect","vector-effect"],["vertAdvY","vert-adv-y"],["vertOriginX","vert-origin-x"],["vertOriginY","vert-origin-y"],["wordSpacing","word-spacing"],["writingMode","writing-mode"],["xmlnsXlink","xmlns:xlink"],["xHeight","x-height"]]),Hg=/^[\u0000-\u001F ]*j[\r\n\t]*a[\r\n\t]*v[\r\n\t]*a[\r\n\t]*s[\r\n\t]*c[\r\n\t]*r[\r\n\t]*i[\r\n\t]*p[\r\n\t]*t[\r\n\t]*:/i;function ja(n){return Hg.test(""+n)?"javascript:throw new Error('React has blocked a javascript: URL as a security precaution.')":n}function ht(){}var Sr=null;function kr(n){return n=n.target||n.srcElement||window,n.correspondingUseElement&&(n=n.correspondingUseElement),n.nodeType===3?n.parentNode:n}var Bl=null,Gl=null;function Yc(n){var e=Dl(n);if(e&&(n=e.stateNode)){var t=n[xe]||null;n:switch(n=e.stateNode,e.type){case"input":if(Er(n,t.value,t.defaultValue,t.defaultValue,t.checked,t.defaultChecked,t.type,t.name),e=t.name,t.type==="radio"&&e!=null){for(t=n;t.parentNode;)t=t.parentNode;for(t=t.querySelectorAll('input[name="'+qe(""+e)+'"][type="radio"]'),e=0;e<t.length;e++){var i=t[e];if(i!==n&&i.form===n.form){var s=i[xe]||null;if(!s)throw Error(r(90));Er(i,s.value,s.defaultValue,s.defaultValue,s.checked,s.defaultChecked,s.type,s.name)}}for(e=0;e<t.length;e++)i=t[e],i.form===n.form&&Ic(i)}break n;case"textarea":Hc(n,t.value,t.defaultValue);break n;case"select":e=t.value,e!=null&&Ll(n,!!t.multiple,e,!1)}}}var Ar=!1;function Qc(n,e,t){if(Ar)return n(e,t);Ar=!0;try{var i=n(e);return i}finally{if(Ar=!1,(Bl!==null||Gl!==null)&&(wu(),Bl&&(e=Bl,n=Gl,Gl=Bl=null,Yc(e),n)))for(e=0;e<n.length;e++)Yc(n[e])}}function wi(n,e){var t=n.stateNode;if(t===null)return null;var i=t[xe]||null;if(i===null)return null;t=i[e];n:switch(e){case"onClick":case"onClickCapture":case"onDoubleClick":case"onDoubleClickCapture":case"onMouseDown":case"onMouseDownCapture":case"onMouseMove":case"onMouseMoveCapture":case"onMouseUp":case"onMouseUpCapture":case"onMouseEnter":(i=!i.disabled)||(n=n.type,i=!(n==="button"||n==="input"||n==="select"||n==="textarea")),n=!i;break n;default:n=!1}if(n)return null;if(t&&typeof t!="function")throw Error(r(231,e,typeof t));return t}var pt=!(typeof window>"u"||typeof window.document>"u"||typeof window.document.createElement>"u"),zr=!1;if(pt)try{var Ci={};Object.defineProperty(Ci,"passive",{get:function(){zr=!0}}),window.addEventListener("test",Ci,Ci),window.removeEventListener("test",Ci,Ci)}catch{zr=!1}var Mt=null,Rr=null,qa=null;function Fc(){if(qa)return qa;var n,e=Rr,t=e.length,i,s="value"in Mt?Mt.value:Mt.textContent,o=s.length;for(n=0;n<t&&e[n]===s[n];n++);var g=t-n;for(i=1;i<=g&&e[t-i]===s[o-i];i++);return qa=s.slice(n,1<i?1-i:void 0)}function Va(n){var e=n.keyCode;return"charCode"in n?(n=n.charCode,n===0&&e===13&&(n=13)):n=e,n===10&&(n=13),32<=n||n===13?n:0}function Ya(){return!0}function Zc(){return!1}function Te(n){function e(t,i,s,o,g){this._reactName=t,this._targetInst=s,this.type=i,this.nativeEvent=o,this.target=g,this.currentTarget=null;for(var v in n)n.hasOwnProperty(v)&&(t=n[v],this[v]=t?t(o):o[v]);return this.isDefaultPrevented=(o.defaultPrevented!=null?o.defaultPrevented:o.returnValue===!1)?Ya:Zc,this.isPropagationStopped=Zc,this}return y(e.prototype,{preventDefault:function(){this.defaultPrevented=!0;var t=this.nativeEvent;t&&(t.preventDefault?t.preventDefault():typeof t.returnValue!="unknown"&&(t.returnValue=!1),this.isDefaultPrevented=Ya)},stopPropagation:function(){var t=this.nativeEvent;t&&(t.stopPropagation?t.stopPropagation():typeof t.cancelBubble!="unknown"&&(t.cancelBubble=!0),this.isPropagationStopped=Ya)},persist:function(){},isPersistent:Ya}),e}var rl={eventPhase:0,bubbles:0,cancelable:0,timeStamp:function(n){return n.timeStamp||Date.now()},defaultPrevented:0,isTrusted:0},Qa=Te(rl),Ni=y({},rl,{view:0,detail:0}),jg=Te(Ni),wr,Cr,Di,Fa=y({},Ni,{screenX:0,screenY:0,clientX:0,clientY:0,pageX:0,pageY:0,ctrlKey:0,shiftKey:0,altKey:0,metaKey:0,getModifierState:Dr,button:0,buttons:0,relatedTarget:function(n){return n.relatedTarget===void 0?n.fromElement===n.srcElement?n.toElement:n.fromElement:n.relatedTarget},movementX:function(n){return"movementX"in n?n.movementX:(n!==Di&&(Di&&n.type==="mousemove"?(wr=n.screenX-Di.screenX,Cr=n.screenY-Di.screenY):Cr=wr=0,Di=n),wr)},movementY:function(n){return"movementY"in n?n.movementY:Cr}}),Kc=Te(Fa),qg=y({},Fa,{dataTransfer:0}),Vg=Te(qg),Yg=y({},Ni,{relatedTarget:0}),Nr=Te(Yg),Qg=y({},rl,{animationName:0,elapsedTime:0,pseudoElement:0}),Fg=Te(Qg),Zg=y({},rl,{clipboardData:function(n){return"clipboardData"in n?n.clipboardData:window.clipboardData}}),Kg=Te(Zg),Jg=y({},rl,{data:0}),Jc=Te(Jg),Wg={Esc:"Escape",Spacebar:" ",Left:"ArrowLeft",Up:"ArrowUp",Right:"ArrowRight",Down:"ArrowDown",Del:"Delete",Win:"OS",Menu:"ContextMenu",Apps:"ContextMenu",Scroll:"ScrollLock",MozPrintableKey:"Unidentified"},$g={8:"Backspace",9:"Tab",12:"Clear",13:"Enter",16:"Shift",17:"Control",18:"Alt",19:"Pause",20:"CapsLock",27:"Escape",32:" ",33:"PageUp",34:"PageDown",35:"End",36:"Home",37:"ArrowLeft",38:"ArrowUp",39:"ArrowRight",40:"ArrowDown",45:"Insert",46:"Delete",112:"F1",113:"F2",114:"F3",115:"F4",116:"F5",117:"F6",118:"F7",119:"F8",120:"F9",121:"F10",122:"F11",123:"F12",144:"NumLock",145:"ScrollLock",224:"Meta"},Pg={Alt:"altKey",Control:"ctrlKey",Meta:"metaKey",Shift:"shiftKey"};function ny(n){var e=this.nativeEvent;return e.getModifierState?e.getModifierState(n):(n=Pg[n])?!!e[n]:!1}function Dr(){return ny}var ey=y({},Ni,{key:function(n){if(n.key){var e=Wg[n.key]||n.key;if(e!=="Unidentified")return e}return n.type==="keypress"?(n=Va(n),n===13?"Enter":String.fromCharCode(n)):n.type==="keydown"||n.type==="keyup"?$g[n.keyCode]||"Unidentified":""},code:0,location:0,ctrlKey:0,shiftKey:0,altKey:0,metaKey:0,repeat:0,locale:0,getModifierState:Dr,charCode:function(n){return n.type==="keypress"?Va(n):0},keyCode:function(n){return n.type==="keydown"||n.type==="keyup"?n.keyCode:0},which:function(n){return n.type==="keypress"?Va(n):n.type==="keydown"||n.type==="keyup"?n.keyCode:0}}),ty=Te(ey),ly=y({},Fa,{pointerId:0,width:0,height:0,pressure:0,tangentialPressure:0,tiltX:0,tiltY:0,twist:0,pointerType:0,isPrimary:0}),Wc=Te(ly),iy=y({},Ni,{touches:0,targetTouches:0,changedTouches:0,altKey:0,metaKey:0,ctrlKey:0,shiftKey:0,getModifierState:Dr}),ay=Te(iy),uy=y({},rl,{propertyName:0,elapsedTime:0,pseudoElement:0}),ry=Te(uy),sy=y({},Fa,{deltaX:function(n){return"deltaX"in n?n.deltaX:"wheelDeltaX"in n?-n.wheelDeltaX:0},deltaY:function(n){return"deltaY"in n?n.deltaY:"wheelDeltaY"in n?-n.wheelDeltaY:"wheelDelta"in n?-n.wheelDelta:0},deltaZ:0,deltaMode:0}),oy=Te(sy),cy=y({},rl,{newState:0,oldState:0}),fy=Te(cy),my=[9,13,27,32],Or=pt&&"CompositionEvent"in window,Oi=null;pt&&"documentMode"in document&&(Oi=document.documentMode);var dy=pt&&"TextEvent"in window&&!Oi,$c=pt&&(!Or||Oi&&8<Oi&&11>=Oi),Pc=" ",nf=!1;function ef(n,e){switch(n){case"keyup":return my.indexOf(e.keyCode)!==-1;case"keydown":return e.keyCode!==229;case"keypress":case"mousedown":case"focusout":return!0;default:return!1}}function tf(n){return n=n.detail,typeof n=="object"&&"data"in n?n.data:null}var Il=!1;function hy(n,e){switch(n){case"compositionend":return tf(e);case"keypress":return e.which!==32?null:(nf=!0,Pc);case"textInput":return n=e.data,n===Pc&&nf?null:n;default:return null}}function py(n,e){if(Il)return n==="compositionend"||!Or&&ef(n,e)?(n=Fc(),qa=Rr=Mt=null,Il=!1,n):null;switch(n){case"paste":return null;case"keypress":if(!(e.ctrlKey||e.altKey||e.metaKey)||e.ctrlKey&&e.altKey){if(e.char&&1<e.char.length)return e.char;if(e.which)return String.fromCharCode(e.which)}return null;case"compositionend":return $c&&e.locale!=="ko"?null:e.data;default:return null}}var gy={color:!0,date:!0,datetime:!0,"datetime-local":!0,email:!0,month:!0,number:!0,password:!0,range:!0,search:!0,tel:!0,text:!0,time:!0,url:!0,week:!0};function lf(n){var e=n&&n.nodeName&&n.nodeName.toLowerCase();return e==="input"?!!gy[n.type]:e==="textarea"}function af(n,e,t,i){Bl?Gl?Gl.push(i):Gl=[i]:Bl=i,e=Uu(e,"onChange"),0<e.length&&(t=new Qa("onChange","change",null,t,i),n.push({event:t,listeners:e}))}var Mi=null,Li=null;function yy(n){Hd(n,0)}function Za(n){var e=Ri(n);if(Ic(e))return n}function uf(n,e){if(n==="change")return e}var rf=!1;if(pt){var Mr;if(pt){var Lr="oninput"in document;if(!Lr){var sf=document.createElement("div");sf.setAttribute("oninput","return;"),Lr=typeof sf.oninput=="function"}Mr=Lr}else Mr=!1;rf=Mr&&(!document.documentMode||9<document.documentMode)}function of(){Mi&&(Mi.detachEvent("onpropertychange",cf),Li=Mi=null)}function cf(n){if(n.propertyName==="value"&&Za(Li)){var e=[];af(e,Li,n,kr(n)),Qc(yy,e)}}function _y(n,e,t){n==="focusin"?(of(),Mi=e,Li=t,Mi.attachEvent("onpropertychange",cf)):n==="focusout"&&of()}function vy(n){if(n==="selectionchange"||n==="keyup"||n==="keydown")return Za(Li)}function by(n,e){if(n==="click")return Za(e)}function Ey(n,e){if(n==="input"||n==="change")return Za(e)}function xy(n,e){return n===e&&(n!==0||1/n===1/e)||n!==n&&e!==e}var De=typeof Object.is=="function"?Object.is:xy;function Ui(n,e){if(De(n,e))return!0;if(typeof n!="object"||n===null||typeof e!="object"||e===null)return!1;var t=Object.keys(n),i=Object.keys(e);if(t.length!==i.length)return!1;for(i=0;i<t.length;i++){var s=t[i];if(!Rl.call(e,s)||!De(n[s],e[s]))return!1}return!0}function ff(n){for(;n&&n.firstChild;)n=n.firstChild;return n}function mf(n,e){var t=ff(n);n=0;for(var i;t;){if(t.nodeType===3){if(i=n+t.textContent.length,n<=e&&i>=e)return{node:t,offset:e-n};n=i}n:{for(;t;){if(t.nextSibling){t=t.nextSibling;break n}t=t.parentNode}t=void 0}t=ff(t)}}function df(n,e){return n&&e?n===e?!0:n&&n.nodeType===3?!1:e&&e.nodeType===3?df(n,e.parentNode):"contains"in n?n.contains(e):n.compareDocumentPosition?!!(n.compareDocumentPosition(e)&16):!1:!1}function hf(n){n=n!=null&&n.ownerDocument!=null&&n.ownerDocument.defaultView!=null?n.ownerDocument.defaultView:window;for(var e=Ha(n.document);e instanceof n.HTMLIFrameElement;){try{var t=typeof e.contentWindow.location.href=="string"}catch{t=!1}if(t)n=e.contentWindow;else break;e=Ha(n.document)}return e}function Ur(n){var e=n&&n.nodeName&&n.nodeName.toLowerCase();return e&&(e==="input"&&(n.type==="text"||n.type==="search"||n.type==="tel"||n.type==="url"||n.type==="password")||e==="textarea"||n.contentEditable==="true")}var Ty=pt&&"documentMode"in document&&11>=document.documentMode,Xl=null,Br=null,Bi=null,Gr=!1;function pf(n,e,t){var i=t.window===t?t.document:t.nodeType===9?t:t.ownerDocument;Gr||Xl==null||Xl!==Ha(i)||(i=Xl,"selectionStart"in i&&Ur(i)?i={start:i.selectionStart,end:i.selectionEnd}:(i=(i.ownerDocument&&i.ownerDocument.defaultView||window).getSelection(),i={anchorNode:i.anchorNode,anchorOffset:i.anchorOffset,focusNode:i.focusNode,focusOffset:i.focusOffset}),Bi&&Ui(Bi,i)||(Bi=i,i=Uu(Br,"onSelect"),0<i.length&&(e=new Qa("onSelect","select",null,e,t),n.push({event:e,listeners:i}),e.target=Xl)))}function sl(n,e){var t={};return t[n.toLowerCase()]=e.toLowerCase(),t["Webkit"+n]="webkit"+e,t["Moz"+n]="moz"+e,t}var Hl={animationend:sl("Animation","AnimationEnd"),animationiteration:sl("Animation","AnimationIteration"),animationstart:sl("Animation","AnimationStart"),transitionrun:sl("Transition","TransitionRun"),transitionstart:sl("Transition","TransitionStart"),transitioncancel:sl("Transition","TransitionCancel"),transitionend:sl("Transition","TransitionEnd")},Ir={},gf={};pt&&(gf=document.createElement("div").style,"AnimationEvent"in window||(delete Hl.animationend.animation,delete Hl.animationiteration.animation,delete Hl.animationstart.animation),"TransitionEvent"in window||delete Hl.transitionend.transition);function ol(n){if(Ir[n])return Ir[n];if(!Hl[n])return n;var e=Hl[n],t;for(t in e)if(e.hasOwnProperty(t)&&t in gf)return Ir[n]=e[t];return n}var yf=ol("animationend"),_f=ol("animationiteration"),vf=ol("animationstart"),Sy=ol("transitionrun"),ky=ol("transitionstart"),Ay=ol("transitioncancel"),bf=ol("transitionend"),Ef=new Map,Xr="abort auxClick beforeToggle cancel canPlay canPlayThrough click close contextMenu copy cut drag dragEnd dragEnter dragExit dragLeave dragOver dragStart drop durationChange emptied encrypted ended error gotPointerCapture input invalid keyDown keyPress keyUp load loadedData loadedMetadata loadStart lostPointerCapture mouseDown mouseMove mouseOut mouseOver mouseUp paste pause play playing pointerCancel pointerDown pointerMove pointerOut pointerOver pointerUp progress rateChange reset resize seeked seeking stalled submit suspend timeUpdate touchCancel touchEnd touchStart volumeChange scroll toggle touchMove waiting wheel".split(" ");Xr.push("scrollEnd");function nt(n,e){Ef.set(n,e),ul(e,[n])}var Ka=typeof reportError=="function"?reportError:function(n){if(typeof window=="object"&&typeof window.ErrorEvent=="function"){var e=new window.ErrorEvent("error",{bubbles:!0,cancelable:!0,message:typeof n=="object"&&n!==null&&typeof n.message=="string"?String(n.message):String(n),error:n});if(!window.dispatchEvent(e))return}else if(typeof process=="object"&&typeof process.emit=="function"){process.emit("uncaughtException",n);return}console.error(n)},Ve=[],jl=0,Hr=0;function Ja(){for(var n=jl,e=Hr=jl=0;e<n;){var t=Ve[e];Ve[e++]=null;var i=Ve[e];Ve[e++]=null;var s=Ve[e];Ve[e++]=null;var o=Ve[e];if(Ve[e++]=null,i!==null&&s!==null){var g=i.pending;g===null?s.next=s:(s.next=g.next,g.next=s),i.pending=s}o!==0&&xf(t,s,o)}}function Wa(n,e,t,i){Ve[jl++]=n,Ve[jl++]=e,Ve[jl++]=t,Ve[jl++]=i,Hr|=i,n.lanes|=i,n=n.alternate,n!==null&&(n.lanes|=i)}function jr(n,e,t,i){return Wa(n,e,t,i),$a(n)}function cl(n,e){return Wa(n,null,null,e),$a(n)}function xf(n,e,t){n.lanes|=t;var i=n.alternate;i!==null&&(i.lanes|=t);for(var s=!1,o=n.return;o!==null;)o.childLanes|=t,i=o.alternate,i!==null&&(i.childLanes|=t),o.tag===22&&(n=o.stateNode,n===null||n._visibility&1||(s=!0)),n=o,o=o.return;return n.tag===3?(o=n.stateNode,s&&e!==null&&(s=31-Hn(t),n=o.hiddenUpdates,i=n[s],i===null?n[s]=[e]:i.push(e),e.lane=t|536870912),o):null}function $a(n){if(50<aa)throw aa=0,Ws=null,Error(r(185));for(var e=n.return;e!==null;)n=e,e=n.return;return n.tag===3?n.stateNode:null}var ql={};function zy(n,e,t,i){this.tag=n,this.key=t,this.sibling=this.child=this.return=this.stateNode=this.type=this.elementType=null,this.index=0,this.refCleanup=this.ref=null,this.pendingProps=e,this.dependencies=this.memoizedState=this.updateQueue=this.memoizedProps=null,this.mode=i,this.subtreeFlags=this.flags=0,this.deletions=null,this.childLanes=this.lanes=0,this.alternate=null}function Oe(n,e,t,i){return new zy(n,e,t,i)}function qr(n){return n=n.prototype,!(!n||!n.isReactComponent)}function gt(n,e){var t=n.alternate;return t===null?(t=Oe(n.tag,e,n.key,n.mode),t.elementType=n.elementType,t.type=n.type,t.stateNode=n.stateNode,t.alternate=n,n.alternate=t):(t.pendingProps=e,t.type=n.type,t.flags=0,t.subtreeFlags=0,t.deletions=null),t.flags=n.flags&65011712,t.childLanes=n.childLanes,t.lanes=n.lanes,t.child=n.child,t.memoizedProps=n.memoizedProps,t.memoizedState=n.memoizedState,t.updateQueue=n.updateQueue,e=n.dependencies,t.dependencies=e===null?null:{lanes:e.lanes,firstContext:e.firstContext},t.sibling=n.sibling,t.index=n.index,t.ref=n.ref,t.refCleanup=n.refCleanup,t}function Tf(n,e){n.flags&=65011714;var t=n.alternate;return t===null?(n.childLanes=0,n.lanes=e,n.child=null,n.subtreeFlags=0,n.memoizedProps=null,n.memoizedState=null,n.updateQueue=null,n.dependencies=null,n.stateNode=null):(n.childLanes=t.childLanes,n.lanes=t.lanes,n.child=t.child,n.subtreeFlags=0,n.deletions=null,n.memoizedProps=t.memoizedProps,n.memoizedState=t.memoizedState,n.updateQueue=t.updateQueue,n.type=t.type,e=t.dependencies,n.dependencies=e===null?null:{lanes:e.lanes,firstContext:e.firstContext}),n}function Pa(n,e,t,i,s,o){var g=0;if(i=n,typeof n=="function")qr(n)&&(g=1);else if(typeof n=="string")g=D_(n,t,en.current)?26:n==="html"||n==="head"||n==="body"?27:5;else n:switch(n){case tn:return n=Oe(31,t,e,s),n.elementType=tn,n.lanes=o,n;case I:return fl(t.children,s,o,e);case Y:g=8,s|=24;break;case O:return n=Oe(12,t,e,s|2),n.elementType=O,n.lanes=o,n;case mn:return n=Oe(13,t,e,s),n.elementType=mn,n.lanes=o,n;case B:return n=Oe(19,t,e,s),n.elementType=B,n.lanes=o,n;default:if(typeof n=="object"&&n!==null)switch(n.$$typeof){case q:g=10;break n;case F:g=9;break n;case on:g=11;break n;case D:g=14;break n;case K:g=16,i=null;break n}g=29,t=Error(r(130,n===null?"null":typeof n,"")),i=null}return e=Oe(g,t,e,s),e.elementType=n,e.type=i,e.lanes=o,e}function fl(n,e,t,i){return n=Oe(7,n,i,e),n.lanes=t,n}function Vr(n,e,t){return n=Oe(6,n,null,e),n.lanes=t,n}function Sf(n){var e=Oe(18,null,null,0);return e.stateNode=n,e}function Yr(n,e,t){return e=Oe(4,n.children!==null?n.children:[],n.key,e),e.lanes=t,e.stateNode={containerInfo:n.containerInfo,pendingChildren:null,implementation:n.implementation},e}var kf=new WeakMap;function Ye(n,e){if(typeof n=="object"&&n!==null){var t=kf.get(n);return t!==void 0?t:(e={value:n,source:e,stack:Ma(e)},kf.set(n,e),e)}return{value:n,source:e,stack:Ma(e)}}var Vl=[],Yl=0,nu=null,Gi=0,Qe=[],Fe=0,Lt=null,it=1,at="";function yt(n,e){Vl[Yl++]=Gi,Vl[Yl++]=nu,nu=n,Gi=e}function Af(n,e,t){Qe[Fe++]=it,Qe[Fe++]=at,Qe[Fe++]=Lt,Lt=n;var i=it;n=at;var s=32-Hn(i)-1;i&=~(1<<s),t+=1;var o=32-Hn(e)+s;if(30<o){var g=s-s%5;o=(i&(1<<g)-1).toString(32),i>>=g,s-=g,it=1<<32-Hn(e)+s|t<<s|i,at=o+n}else it=1<<o|t<<s|i,at=n}function Qr(n){n.return!==null&&(yt(n,1),Af(n,1,0))}function Fr(n){for(;n===nu;)nu=Vl[--Yl],Vl[Yl]=null,Gi=Vl[--Yl],Vl[Yl]=null;for(;n===Lt;)Lt=Qe[--Fe],Qe[Fe]=null,at=Qe[--Fe],Qe[Fe]=null,it=Qe[--Fe],Qe[Fe]=null}function zf(n,e){Qe[Fe++]=it,Qe[Fe++]=at,Qe[Fe++]=Lt,it=e.id,at=e.overflow,Lt=n}var oe=null,Yn=null,wn=!1,Ut=null,Ze=!1,Zr=Error(r(519));function Bt(n){var e=Error(r(418,1<arguments.length&&arguments[1]!==void 0&&arguments[1]?"text":"HTML",""));throw Ii(Ye(e,n)),Zr}function Rf(n){var e=n.stateNode,t=n.type,i=n.memoizedProps;switch(e[se]=n,e[xe]=i,t){case"dialog":Sn("cancel",e),Sn("close",e);break;case"iframe":case"object":case"embed":Sn("load",e);break;case"video":case"audio":for(t=0;t<ra.length;t++)Sn(ra[t],e);break;case"source":Sn("error",e);break;case"img":case"image":case"link":Sn("error",e),Sn("load",e);break;case"details":Sn("toggle",e);break;case"input":Sn("invalid",e),Xc(e,i.value,i.defaultValue,i.checked,i.defaultChecked,i.type,i.name,!0);break;case"select":Sn("invalid",e);break;case"textarea":Sn("invalid",e),jc(e,i.value,i.defaultValue,i.children)}t=i.children,typeof t!="string"&&typeof t!="number"&&typeof t!="bigint"||e.textContent===""+t||i.suppressHydrationWarning===!0||Yd(e.textContent,t)?(i.popover!=null&&(Sn("beforetoggle",e),Sn("toggle",e)),i.onScroll!=null&&Sn("scroll",e),i.onScrollEnd!=null&&Sn("scrollend",e),i.onClick!=null&&(e.onclick=ht),e=!0):e=!1,e||Bt(n,!0)}function wf(n){for(oe=n.return;oe;)switch(oe.tag){case 5:case 31:case 13:Ze=!1;return;case 27:case 3:Ze=!0;return;default:oe=oe.return}}function Ql(n){if(n!==oe)return!1;if(!wn)return wf(n),wn=!0,!1;var e=n.tag,t;if((t=e!==3&&e!==27)&&((t=e===5)&&(t=n.type,t=!(t!=="form"&&t!=="button")||mo(n.type,n.memoizedProps)),t=!t),t&&Yn&&Bt(n),wf(n),e===13){if(n=n.memoizedState,n=n!==null?n.dehydrated:null,!n)throw Error(r(317));Yn=nh(n)}else if(e===31){if(n=n.memoizedState,n=n!==null?n.dehydrated:null,!n)throw Error(r(317));Yn=nh(n)}else e===27?(e=Yn,Wt(n.type)?(n=_o,_o=null,Yn=n):Yn=e):Yn=oe?Je(n.stateNode.nextSibling):null;return!0}function ml(){Yn=oe=null,wn=!1}function Kr(){var n=Ut;return n!==null&&(ze===null?ze=n:ze.push.apply(ze,n),Ut=null),n}function Ii(n){Ut===null?Ut=[n]:Ut.push(n)}var Jr=k(null),dl=null,_t=null;function Gt(n,e,t){x(Jr,e._currentValue),e._currentValue=t}function vt(n){n._currentValue=Jr.current,X(Jr)}function Wr(n,e,t){for(;n!==null;){var i=n.alternate;if((n.childLanes&e)!==e?(n.childLanes|=e,i!==null&&(i.childLanes|=e)):i!==null&&(i.childLanes&e)!==e&&(i.childLanes|=e),n===t)break;n=n.return}}function $r(n,e,t,i){var s=n.child;for(s!==null&&(s.return=n);s!==null;){var o=s.dependencies;if(o!==null){var g=s.child;o=o.firstContext;n:for(;o!==null;){var v=o;o=s;for(var S=0;S<e.length;S++)if(v.context===e[S]){o.lanes|=t,v=o.alternate,v!==null&&(v.lanes|=t),Wr(o.return,t,n),i||(g=null);break n}o=v.next}}else if(s.tag===18){if(g=s.return,g===null)throw Error(r(341));g.lanes|=t,o=g.alternate,o!==null&&(o.lanes|=t),Wr(g,t,n),g=null}else g=s.child;if(g!==null)g.return=s;else for(g=s;g!==null;){if(g===n){g=null;break}if(s=g.sibling,s!==null){s.return=g.return,g=s;break}g=g.return}s=g}}function Fl(n,e,t,i){n=null;for(var s=e,o=!1;s!==null;){if(!o){if((s.flags&524288)!==0)o=!0;else if((s.flags&262144)!==0)break}if(s.tag===10){var g=s.alternate;if(g===null)throw Error(r(387));if(g=g.memoizedProps,g!==null){var v=s.type;De(s.pendingProps.value,g.value)||(n!==null?n.push(v):n=[v])}}else if(s===An.current){if(g=s.alternate,g===null)throw Error(r(387));g.memoizedState.memoizedState!==s.memoizedState.memoizedState&&(n!==null?n.push(ma):n=[ma])}s=s.return}n!==null&&$r(e,n,t,i),e.flags|=262144}function eu(n){for(n=n.firstContext;n!==null;){if(!De(n.context._currentValue,n.memoizedValue))return!0;n=n.next}return!1}function hl(n){dl=n,_t=null,n=n.dependencies,n!==null&&(n.firstContext=null)}function ce(n){return Cf(dl,n)}function tu(n,e){return dl===null&&hl(n),Cf(n,e)}function Cf(n,e){var t=e._currentValue;if(e={context:e,memoizedValue:t,next:null},_t===null){if(n===null)throw Error(r(308));_t=e,n.dependencies={lanes:0,firstContext:e},n.flags|=524288}else _t=_t.next=e;return t}var Ry=typeof AbortController<"u"?AbortController:function(){var n=[],e=this.signal={aborted:!1,addEventListener:function(t,i){n.push(i)}};this.abort=function(){e.aborted=!0,n.forEach(function(t){return t()})}},wy=l.unstable_scheduleCallback,Cy=l.unstable_NormalPriority,Pn={$$typeof:q,Consumer:null,Provider:null,_currentValue:null,_currentValue2:null,_threadCount:0};function Pr(){return{controller:new Ry,data:new Map,refCount:0}}function Xi(n){n.refCount--,n.refCount===0&&wy(Cy,function(){n.controller.abort()})}var Hi=null,ns=0,Zl=0,Kl=null;function Ny(n,e){if(Hi===null){var t=Hi=[];ns=0,Zl=lo(),Kl={status:"pending",value:void 0,then:function(i){t.push(i)}}}return ns++,e.then(Nf,Nf),e}function Nf(){if(--ns===0&&Hi!==null){Kl!==null&&(Kl.status="fulfilled");var n=Hi;Hi=null,Zl=0,Kl=null;for(var e=0;e<n.length;e++)(0,n[e])()}}function Dy(n,e){var t=[],i={status:"pending",value:null,reason:null,then:function(s){t.push(s)}};return n.then(function(){i.status="fulfilled",i.value=e;for(var s=0;s<t.length;s++)(0,t[s])(e)},function(s){for(i.status="rejected",i.reason=s,s=0;s<t.length;s++)(0,t[s])(void 0)}),i}var Df=L.S;L.S=function(n,e){pd=ye(),typeof e=="object"&&e!==null&&typeof e.then=="function"&&Ny(n,e),Df!==null&&Df(n,e)};var pl=k(null);function es(){var n=pl.current;return n!==null?n:jn.pooledCache}function lu(n,e){e===null?x(pl,pl.current):x(pl,e.pool)}function Of(){var n=es();return n===null?null:{parent:Pn._currentValue,pool:n}}var Jl=Error(r(460)),ts=Error(r(474)),iu=Error(r(542)),au={then:function(){}};function Mf(n){return n=n.status,n==="fulfilled"||n==="rejected"}function Lf(n,e,t){switch(t=n[t],t===void 0?n.push(e):t!==e&&(e.then(ht,ht),e=t),e.status){case"fulfilled":return e.value;case"rejected":throw n=e.reason,Bf(n),n;default:if(typeof e.status=="string")e.then(ht,ht);else{if(n=jn,n!==null&&100<n.shellSuspendCounter)throw Error(r(482));n=e,n.status="pending",n.then(function(i){if(e.status==="pending"){var s=e;s.status="fulfilled",s.value=i}},function(i){if(e.status==="pending"){var s=e;s.status="rejected",s.reason=i}})}switch(e.status){case"fulfilled":return e.value;case"rejected":throw n=e.reason,Bf(n),n}throw yl=e,Jl}}function gl(n){try{var e=n._init;return e(n._payload)}catch(t){throw t!==null&&typeof t=="object"&&typeof t.then=="function"?(yl=t,Jl):t}}var yl=null;function Uf(){if(yl===null)throw Error(r(459));var n=yl;return yl=null,n}function Bf(n){if(n===Jl||n===iu)throw Error(r(483))}var Wl=null,ji=0;function uu(n){var e=ji;return ji+=1,Wl===null&&(Wl=[]),Lf(Wl,n,e)}function qi(n,e){e=e.props.ref,n.ref=e!==void 0?e:null}function ru(n,e){throw e.$$typeof===E?Error(r(525)):(n=Object.prototype.toString.call(e),Error(r(31,n==="[object Object]"?"object with keys {"+Object.keys(e).join(", ")+"}":n)))}function Gf(n){function e(R,A){if(n){var C=R.deletions;C===null?(R.deletions=[A],R.flags|=16):C.push(A)}}function t(R,A){if(!n)return null;for(;A!==null;)e(R,A),A=A.sibling;return null}function i(R){for(var A=new Map;R!==null;)R.key!==null?A.set(R.key,R):A.set(R.index,R),R=R.sibling;return A}function s(R,A){return R=gt(R,A),R.index=0,R.sibling=null,R}function o(R,A,C){return R.index=C,n?(C=R.alternate,C!==null?(C=C.index,C<A?(R.flags|=67108866,A):C):(R.flags|=67108866,A)):(R.flags|=1048576,A)}function g(R){return n&&R.alternate===null&&(R.flags|=67108866),R}function v(R,A,C,j){return A===null||A.tag!==6?(A=Vr(C,R.mode,j),A.return=R,A):(A=s(A,C),A.return=R,A)}function S(R,A,C,j){var fn=C.type;return fn===I?G(R,A,C.props.children,j,C.key):A!==null&&(A.elementType===fn||typeof fn=="object"&&fn!==null&&fn.$$typeof===K&&gl(fn)===A.type)?(A=s(A,C.props),qi(A,C),A.return=R,A):(A=Pa(C.type,C.key,C.props,null,R.mode,j),qi(A,C),A.return=R,A)}function N(R,A,C,j){return A===null||A.tag!==4||A.stateNode.containerInfo!==C.containerInfo||A.stateNode.implementation!==C.implementation?(A=Yr(C,R.mode,j),A.return=R,A):(A=s(A,C.children||[]),A.return=R,A)}function G(R,A,C,j,fn){return A===null||A.tag!==7?(A=fl(C,R.mode,j,fn),A.return=R,A):(A=s(A,C),A.return=R,A)}function V(R,A,C){if(typeof A=="string"&&A!==""||typeof A=="number"||typeof A=="bigint")return A=Vr(""+A,R.mode,C),A.return=R,A;if(typeof A=="object"&&A!==null){switch(A.$$typeof){case b:return C=Pa(A.type,A.key,A.props,null,R.mode,C),qi(C,A),C.return=R,C;case z:return A=Yr(A,R.mode,C),A.return=R,A;case K:return A=gl(A),V(R,A,C)}if(W(A)||P(A))return A=fl(A,R.mode,C,null),A.return=R,A;if(typeof A.then=="function")return V(R,uu(A),C);if(A.$$typeof===q)return V(R,tu(R,A),C);ru(R,A)}return null}function M(R,A,C,j){var fn=A!==null?A.key:null;if(typeof C=="string"&&C!==""||typeof C=="number"||typeof C=="bigint")return fn!==null?null:v(R,A,""+C,j);if(typeof C=="object"&&C!==null){switch(C.$$typeof){case b:return C.key===fn?S(R,A,C,j):null;case z:return C.key===fn?N(R,A,C,j):null;case K:return C=gl(C),M(R,A,C,j)}if(W(C)||P(C))return fn!==null?null:G(R,A,C,j,null);if(typeof C.then=="function")return M(R,A,uu(C),j);if(C.$$typeof===q)return M(R,A,tu(R,C),j);ru(R,C)}return null}function U(R,A,C,j,fn){if(typeof j=="string"&&j!==""||typeof j=="number"||typeof j=="bigint")return R=R.get(C)||null,v(A,R,""+j,fn);if(typeof j=="object"&&j!==null){switch(j.$$typeof){case b:return R=R.get(j.key===null?C:j.key)||null,S(A,R,j,fn);case z:return R=R.get(j.key===null?C:j.key)||null,N(A,R,j,fn);case K:return j=gl(j),U(R,A,C,j,fn)}if(W(j)||P(j))return R=R.get(C)||null,G(A,R,j,fn,null);if(typeof j.then=="function")return U(R,A,C,uu(j),fn);if(j.$$typeof===q)return U(R,A,C,tu(A,j),fn);ru(A,j)}return null}function an(R,A,C,j){for(var fn=null,Nn=null,rn=A,vn=A=0,Rn=null;rn!==null&&vn<C.length;vn++){rn.index>vn?(Rn=rn,rn=null):Rn=rn.sibling;var Dn=M(R,rn,C[vn],j);if(Dn===null){rn===null&&(rn=Rn);break}n&&rn&&Dn.alternate===null&&e(R,rn),A=o(Dn,A,vn),Nn===null?fn=Dn:Nn.sibling=Dn,Nn=Dn,rn=Rn}if(vn===C.length)return t(R,rn),wn&&yt(R,vn),fn;if(rn===null){for(;vn<C.length;vn++)rn=V(R,C[vn],j),rn!==null&&(A=o(rn,A,vn),Nn===null?fn=rn:Nn.sibling=rn,Nn=rn);return wn&&yt(R,vn),fn}for(rn=i(rn);vn<C.length;vn++)Rn=U(rn,R,vn,C[vn],j),Rn!==null&&(n&&Rn.alternate!==null&&rn.delete(Rn.key===null?vn:Rn.key),A=o(Rn,A,vn),Nn===null?fn=Rn:Nn.sibling=Rn,Nn=Rn);return n&&rn.forEach(function(tl){return e(R,tl)}),wn&&yt(R,vn),fn}function hn(R,A,C,j){if(C==null)throw Error(r(151));for(var fn=null,Nn=null,rn=A,vn=A=0,Rn=null,Dn=C.next();rn!==null&&!Dn.done;vn++,Dn=C.next()){rn.index>vn?(Rn=rn,rn=null):Rn=rn.sibling;var tl=M(R,rn,Dn.value,j);if(tl===null){rn===null&&(rn=Rn);break}n&&rn&&tl.alternate===null&&e(R,rn),A=o(tl,A,vn),Nn===null?fn=tl:Nn.sibling=tl,Nn=tl,rn=Rn}if(Dn.done)return t(R,rn),wn&&yt(R,vn),fn;if(rn===null){for(;!Dn.done;vn++,Dn=C.next())Dn=V(R,Dn.value,j),Dn!==null&&(A=o(Dn,A,vn),Nn===null?fn=Dn:Nn.sibling=Dn,Nn=Dn);return wn&&yt(R,vn),fn}for(rn=i(rn);!Dn.done;vn++,Dn=C.next())Dn=U(rn,R,vn,Dn.value,j),Dn!==null&&(n&&Dn.alternate!==null&&rn.delete(Dn.key===null?vn:Dn.key),A=o(Dn,A,vn),Nn===null?fn=Dn:Nn.sibling=Dn,Nn=Dn);return n&&rn.forEach(function(q_){return e(R,q_)}),wn&&yt(R,vn),fn}function Xn(R,A,C,j){if(typeof C=="object"&&C!==null&&C.type===I&&C.key===null&&(C=C.props.children),typeof C=="object"&&C!==null){switch(C.$$typeof){case b:n:{for(var fn=C.key;A!==null;){if(A.key===fn){if(fn=C.type,fn===I){if(A.tag===7){t(R,A.sibling),j=s(A,C.props.children),j.return=R,R=j;break n}}else if(A.elementType===fn||typeof fn=="object"&&fn!==null&&fn.$$typeof===K&&gl(fn)===A.type){t(R,A.sibling),j=s(A,C.props),qi(j,C),j.return=R,R=j;break n}t(R,A);break}else e(R,A);A=A.sibling}C.type===I?(j=fl(C.props.children,R.mode,j,C.key),j.return=R,R=j):(j=Pa(C.type,C.key,C.props,null,R.mode,j),qi(j,C),j.return=R,R=j)}return g(R);case z:n:{for(fn=C.key;A!==null;){if(A.key===fn)if(A.tag===4&&A.stateNode.containerInfo===C.containerInfo&&A.stateNode.implementation===C.implementation){t(R,A.sibling),j=s(A,C.children||[]),j.return=R,R=j;break n}else{t(R,A);break}else e(R,A);A=A.sibling}j=Yr(C,R.mode,j),j.return=R,R=j}return g(R);case K:return C=gl(C),Xn(R,A,C,j)}if(W(C))return an(R,A,C,j);if(P(C)){if(fn=P(C),typeof fn!="function")throw Error(r(150));return C=fn.call(C),hn(R,A,C,j)}if(typeof C.then=="function")return Xn(R,A,uu(C),j);if(C.$$typeof===q)return Xn(R,A,tu(R,C),j);ru(R,C)}return typeof C=="string"&&C!==""||typeof C=="number"||typeof C=="bigint"?(C=""+C,A!==null&&A.tag===6?(t(R,A.sibling),j=s(A,C),j.return=R,R=j):(t(R,A),j=Vr(C,R.mode,j),j.return=R,R=j),g(R)):t(R,A)}return function(R,A,C,j){try{ji=0;var fn=Xn(R,A,C,j);return Wl=null,fn}catch(rn){if(rn===Jl||rn===iu)throw rn;var Nn=Oe(29,rn,null,R.mode);return Nn.lanes=j,Nn.return=R,Nn}finally{}}}var _l=Gf(!0),If=Gf(!1),It=!1;function ls(n){n.updateQueue={baseState:n.memoizedState,firstBaseUpdate:null,lastBaseUpdate:null,shared:{pending:null,lanes:0,hiddenCallbacks:null},callbacks:null}}function is(n,e){n=n.updateQueue,e.updateQueue===n&&(e.updateQueue={baseState:n.baseState,firstBaseUpdate:n.firstBaseUpdate,lastBaseUpdate:n.lastBaseUpdate,shared:n.shared,callbacks:null})}function Xt(n){return{lane:n,tag:0,payload:null,callback:null,next:null}}function Ht(n,e,t){var i=n.updateQueue;if(i===null)return null;if(i=i.shared,(On&2)!==0){var s=i.pending;return s===null?e.next=e:(e.next=s.next,s.next=e),i.pending=e,e=$a(n),xf(n,null,t),e}return Wa(n,i,e,t),$a(n)}function Vi(n,e,t){if(e=e.updateQueue,e!==null&&(e=e.shared,(t&4194048)!==0)){var i=e.lanes;i&=n.pendingLanes,t|=i,e.lanes=t,wc(n,t)}}function as(n,e){var t=n.updateQueue,i=n.alternate;if(i!==null&&(i=i.updateQueue,t===i)){var s=null,o=null;if(t=t.firstBaseUpdate,t!==null){do{var g={lane:t.lane,tag:t.tag,payload:t.payload,callback:null,next:null};o===null?s=o=g:o=o.next=g,t=t.next}while(t!==null);o===null?s=o=e:o=o.next=e}else s=o=e;t={baseState:i.baseState,firstBaseUpdate:s,lastBaseUpdate:o,shared:i.shared,callbacks:i.callbacks},n.updateQueue=t;return}n=t.lastBaseUpdate,n===null?t.firstBaseUpdate=e:n.next=e,t.lastBaseUpdate=e}var us=!1;function Yi(){if(us){var n=Kl;if(n!==null)throw n}}function Qi(n,e,t,i){us=!1;var s=n.updateQueue;It=!1;var o=s.firstBaseUpdate,g=s.lastBaseUpdate,v=s.shared.pending;if(v!==null){s.shared.pending=null;var S=v,N=S.next;S.next=null,g===null?o=N:g.next=N,g=S;var G=n.alternate;G!==null&&(G=G.updateQueue,v=G.lastBaseUpdate,v!==g&&(v===null?G.firstBaseUpdate=N:v.next=N,G.lastBaseUpdate=S))}if(o!==null){var V=s.baseState;g=0,G=N=S=null,v=o;do{var M=v.lane&-536870913,U=M!==v.lane;if(U?(zn&M)===M:(i&M)===M){M!==0&&M===Zl&&(us=!0),G!==null&&(G=G.next={lane:0,tag:v.tag,payload:v.payload,callback:null,next:null});n:{var an=n,hn=v;M=e;var Xn=t;switch(hn.tag){case 1:if(an=hn.payload,typeof an=="function"){V=an.call(Xn,V,M);break n}V=an;break n;case 3:an.flags=an.flags&-65537|128;case 0:if(an=hn.payload,M=typeof an=="function"?an.call(Xn,V,M):an,M==null)break n;V=y({},V,M);break n;case 2:It=!0}}M=v.callback,M!==null&&(n.flags|=64,U&&(n.flags|=8192),U=s.callbacks,U===null?s.callbacks=[M]:U.push(M))}else U={lane:M,tag:v.tag,payload:v.payload,callback:v.callback,next:null},G===null?(N=G=U,S=V):G=G.next=U,g|=M;if(v=v.next,v===null){if(v=s.shared.pending,v===null)break;U=v,v=U.next,U.next=null,s.lastBaseUpdate=U,s.shared.pending=null}}while(!0);G===null&&(S=V),s.baseState=S,s.firstBaseUpdate=N,s.lastBaseUpdate=G,o===null&&(s.shared.lanes=0),Qt|=g,n.lanes=g,n.memoizedState=V}}function Xf(n,e){if(typeof n!="function")throw Error(r(191,n));n.call(e)}function Hf(n,e){var t=n.callbacks;if(t!==null)for(n.callbacks=null,n=0;n<t.length;n++)Xf(t[n],e)}var $l=k(null),su=k(0);function jf(n,e){n=Rt,x(su,n),x($l,e),Rt=n|e.baseLanes}function rs(){x(su,Rt),x($l,$l.current)}function ss(){Rt=su.current,X($l),X(su)}var Me=k(null),Ke=null;function jt(n){var e=n.alternate;x(Wn,Wn.current&1),x(Me,n),Ke===null&&(e===null||$l.current!==null||e.memoizedState!==null)&&(Ke=n)}function os(n){x(Wn,Wn.current),x(Me,n),Ke===null&&(Ke=n)}function qf(n){n.tag===22?(x(Wn,Wn.current),x(Me,n),Ke===null&&(Ke=n)):qt()}function qt(){x(Wn,Wn.current),x(Me,Me.current)}function Le(n){X(Me),Ke===n&&(Ke=null),X(Wn)}var Wn=k(0);function ou(n){for(var e=n;e!==null;){if(e.tag===13){var t=e.memoizedState;if(t!==null&&(t=t.dehydrated,t===null||go(t)||yo(t)))return e}else if(e.tag===19&&(e.memoizedProps.revealOrder==="forwards"||e.memoizedProps.revealOrder==="backwards"||e.memoizedProps.revealOrder==="unstable_legacy-backwards"||e.memoizedProps.revealOrder==="together")){if((e.flags&128)!==0)return e}else if(e.child!==null){e.child.return=e,e=e.child;continue}if(e===n)break;for(;e.sibling===null;){if(e.return===null||e.return===n)return null;e=e.return}e.sibling.return=e.return,e=e.sibling}return null}var bt=0,_n=null,Gn=null,ne=null,cu=!1,Pl=!1,vl=!1,fu=0,Fi=0,ni=null,Oy=0;function Kn(){throw Error(r(321))}function cs(n,e){if(e===null)return!1;for(var t=0;t<e.length&&t<n.length;t++)if(!De(n[t],e[t]))return!1;return!0}function fs(n,e,t,i,s,o){return bt=o,_n=e,e.memoizedState=null,e.updateQueue=null,e.lanes=0,L.H=n===null||n.memoizedState===null?Am:As,vl=!1,o=t(i,s),vl=!1,Pl&&(o=Yf(e,t,i,s)),Vf(n),o}function Vf(n){L.H=Ji;var e=Gn!==null&&Gn.next!==null;if(bt=0,ne=Gn=_n=null,cu=!1,Fi=0,ni=null,e)throw Error(r(300));n===null||ee||(n=n.dependencies,n!==null&&eu(n)&&(ee=!0))}function Yf(n,e,t,i){_n=n;var s=0;do{if(Pl&&(ni=null),Fi=0,Pl=!1,25<=s)throw Error(r(301));if(s+=1,ne=Gn=null,n.updateQueue!=null){var o=n.updateQueue;o.lastEffect=null,o.events=null,o.stores=null,o.memoCache!=null&&(o.memoCache.index=0)}L.H=zm,o=e(t,i)}while(Pl);return o}function My(){var n=L.H,e=n.useState()[0];return e=typeof e.then=="function"?Zi(e):e,n=n.useState()[0],(Gn!==null?Gn.memoizedState:null)!==n&&(_n.flags|=1024),e}function ms(){var n=fu!==0;return fu=0,n}function ds(n,e,t){e.updateQueue=n.updateQueue,e.flags&=-2053,n.lanes&=~t}function hs(n){if(cu){for(n=n.memoizedState;n!==null;){var e=n.queue;e!==null&&(e.pending=null),n=n.next}cu=!1}bt=0,ne=Gn=_n=null,Pl=!1,Fi=fu=0,ni=null}function ve(){var n={memoizedState:null,baseState:null,baseQueue:null,queue:null,next:null};return ne===null?_n.memoizedState=ne=n:ne=ne.next=n,ne}function $n(){if(Gn===null){var n=_n.alternate;n=n!==null?n.memoizedState:null}else n=Gn.next;var e=ne===null?_n.memoizedState:ne.next;if(e!==null)ne=e,Gn=n;else{if(n===null)throw _n.alternate===null?Error(r(467)):Error(r(310));Gn=n,n={memoizedState:Gn.memoizedState,baseState:Gn.baseState,baseQueue:Gn.baseQueue,queue:Gn.queue,next:null},ne===null?_n.memoizedState=ne=n:ne=ne.next=n}return ne}function mu(){return{lastEffect:null,events:null,stores:null,memoCache:null}}function Zi(n){var e=Fi;return Fi+=1,ni===null&&(ni=[]),n=Lf(ni,n,e),e=_n,(ne===null?e.memoizedState:ne.next)===null&&(e=e.alternate,L.H=e===null||e.memoizedState===null?Am:As),n}function du(n){if(n!==null&&typeof n=="object"){if(typeof n.then=="function")return Zi(n);if(n.$$typeof===q)return ce(n)}throw Error(r(438,String(n)))}function ps(n){var e=null,t=_n.updateQueue;if(t!==null&&(e=t.memoCache),e==null){var i=_n.alternate;i!==null&&(i=i.updateQueue,i!==null&&(i=i.memoCache,i!=null&&(e={data:i.data.map(function(s){return s.slice()}),index:0})))}if(e==null&&(e={data:[],index:0}),t===null&&(t=mu(),_n.updateQueue=t),t.memoCache=e,t=e.data[e.index],t===void 0)for(t=e.data[e.index]=Array(n),i=0;i<n;i++)t[i]=w;return e.index++,t}function Et(n,e){return typeof e=="function"?e(n):e}function hu(n){var e=$n();return gs(e,Gn,n)}function gs(n,e,t){var i=n.queue;if(i===null)throw Error(r(311));i.lastRenderedReducer=t;var s=n.baseQueue,o=i.pending;if(o!==null){if(s!==null){var g=s.next;s.next=o.next,o.next=g}e.baseQueue=s=o,i.pending=null}if(o=n.baseState,s===null)n.memoizedState=o;else{e=s.next;var v=g=null,S=null,N=e,G=!1;do{var V=N.lane&-536870913;if(V!==N.lane?(zn&V)===V:(bt&V)===V){var M=N.revertLane;if(M===0)S!==null&&(S=S.next={lane:0,revertLane:0,gesture:null,action:N.action,hasEagerState:N.hasEagerState,eagerState:N.eagerState,next:null}),V===Zl&&(G=!0);else if((bt&M)===M){N=N.next,M===Zl&&(G=!0);continue}else V={lane:0,revertLane:N.revertLane,gesture:null,action:N.action,hasEagerState:N.hasEagerState,eagerState:N.eagerState,next:null},S===null?(v=S=V,g=o):S=S.next=V,_n.lanes|=M,Qt|=M;V=N.action,vl&&t(o,V),o=N.hasEagerState?N.eagerState:t(o,V)}else M={lane:V,revertLane:N.revertLane,gesture:N.gesture,action:N.action,hasEagerState:N.hasEagerState,eagerState:N.eagerState,next:null},S===null?(v=S=M,g=o):S=S.next=M,_n.lanes|=V,Qt|=V;N=N.next}while(N!==null&&N!==e);if(S===null?g=o:S.next=v,!De(o,n.memoizedState)&&(ee=!0,G&&(t=Kl,t!==null)))throw t;n.memoizedState=o,n.baseState=g,n.baseQueue=S,i.lastRenderedState=o}return s===null&&(i.lanes=0),[n.memoizedState,i.dispatch]}function ys(n){var e=$n(),t=e.queue;if(t===null)throw Error(r(311));t.lastRenderedReducer=n;var i=t.dispatch,s=t.pending,o=e.memoizedState;if(s!==null){t.pending=null;var g=s=s.next;do o=n(o,g.action),g=g.next;while(g!==s);De(o,e.memoizedState)||(ee=!0),e.memoizedState=o,e.baseQueue===null&&(e.baseState=o),t.lastRenderedState=o}return[o,i]}function Qf(n,e,t){var i=_n,s=$n(),o=wn;if(o){if(t===void 0)throw Error(r(407));t=t()}else t=e();var g=!De((Gn||s).memoizedState,t);if(g&&(s.memoizedState=t,ee=!0),s=s.queue,bs(Kf.bind(null,i,s,n),[n]),s.getSnapshot!==e||g||ne!==null&&ne.memoizedState.tag&1){if(i.flags|=2048,ei(9,{destroy:void 0},Zf.bind(null,i,s,t,e),null),jn===null)throw Error(r(349));o||(bt&127)!==0||Ff(i,e,t)}return t}function Ff(n,e,t){n.flags|=16384,n={getSnapshot:e,value:t},e=_n.updateQueue,e===null?(e=mu(),_n.updateQueue=e,e.stores=[n]):(t=e.stores,t===null?e.stores=[n]:t.push(n))}function Zf(n,e,t,i){e.value=t,e.getSnapshot=i,Jf(e)&&Wf(n)}function Kf(n,e,t){return t(function(){Jf(e)&&Wf(n)})}function Jf(n){var e=n.getSnapshot;n=n.value;try{var t=e();return!De(n,t)}catch{return!0}}function Wf(n){var e=cl(n,2);e!==null&&Re(e,n,2)}function _s(n){var e=ve();if(typeof n=="function"){var t=n;if(n=t(),vl){Ee(!0);try{t()}finally{Ee(!1)}}}return e.memoizedState=e.baseState=n,e.queue={pending:null,lanes:0,dispatch:null,lastRenderedReducer:Et,lastRenderedState:n},e}function $f(n,e,t,i){return n.baseState=t,gs(n,Gn,typeof i=="function"?i:Et)}function Ly(n,e,t,i,s){if(yu(n))throw Error(r(485));if(n=e.action,n!==null){var o={payload:s,action:n,next:null,isTransition:!0,status:"pending",value:null,reason:null,listeners:[],then:function(g){o.listeners.push(g)}};L.T!==null?t(!0):o.isTransition=!1,i(o),t=e.pending,t===null?(o.next=e.pending=o,Pf(e,o)):(o.next=t.next,e.pending=t.next=o)}}function Pf(n,e){var t=e.action,i=e.payload,s=n.state;if(e.isTransition){var o=L.T,g={};L.T=g;try{var v=t(s,i),S=L.S;S!==null&&S(g,v),nm(n,e,v)}catch(N){vs(n,e,N)}finally{o!==null&&g.types!==null&&(o.types=g.types),L.T=o}}else try{o=t(s,i),nm(n,e,o)}catch(N){vs(n,e,N)}}function nm(n,e,t){t!==null&&typeof t=="object"&&typeof t.then=="function"?t.then(function(i){em(n,e,i)},function(i){return vs(n,e,i)}):em(n,e,t)}function em(n,e,t){e.status="fulfilled",e.value=t,tm(e),n.state=t,e=n.pending,e!==null&&(t=e.next,t===e?n.pending=null:(t=t.next,e.next=t,Pf(n,t)))}function vs(n,e,t){var i=n.pending;if(n.pending=null,i!==null){i=i.next;do e.status="rejected",e.reason=t,tm(e),e=e.next;while(e!==i)}n.action=null}function tm(n){n=n.listeners;for(var e=0;e<n.length;e++)(0,n[e])()}function lm(n,e){return e}function im(n,e){if(wn){var t=jn.formState;if(t!==null){n:{var i=_n;if(wn){if(Yn){e:{for(var s=Yn,o=Ze;s.nodeType!==8;){if(!o){s=null;break e}if(s=Je(s.nextSibling),s===null){s=null;break e}}o=s.data,s=o==="F!"||o==="F"?s:null}if(s){Yn=Je(s.nextSibling),i=s.data==="F!";break n}}Bt(i)}i=!1}i&&(e=t[0])}}return t=ve(),t.memoizedState=t.baseState=e,i={pending:null,lanes:0,dispatch:null,lastRenderedReducer:lm,lastRenderedState:e},t.queue=i,t=Tm.bind(null,_n,i),i.dispatch=t,i=_s(!1),o=ks.bind(null,_n,!1,i.queue),i=ve(),s={state:e,dispatch:null,action:n,pending:null},i.queue=s,t=Ly.bind(null,_n,s,o,t),s.dispatch=t,i.memoizedState=n,[e,t,!1]}function am(n){var e=$n();return um(e,Gn,n)}function um(n,e,t){if(e=gs(n,e,lm)[0],n=hu(Et)[0],typeof e=="object"&&e!==null&&typeof e.then=="function")try{var i=Zi(e)}catch(g){throw g===Jl?iu:g}else i=e;e=$n();var s=e.queue,o=s.dispatch;return t!==e.memoizedState&&(_n.flags|=2048,ei(9,{destroy:void 0},Uy.bind(null,s,t),null)),[i,o,n]}function Uy(n,e){n.action=e}function rm(n){var e=$n(),t=Gn;if(t!==null)return um(e,t,n);$n(),e=e.memoizedState,t=$n();var i=t.queue.dispatch;return t.memoizedState=n,[e,i,!1]}function ei(n,e,t,i){return n={tag:n,create:t,deps:i,inst:e,next:null},e=_n.updateQueue,e===null&&(e=mu(),_n.updateQueue=e),t=e.lastEffect,t===null?e.lastEffect=n.next=n:(i=t.next,t.next=n,n.next=i,e.lastEffect=n),n}function sm(){return $n().memoizedState}function pu(n,e,t,i){var s=ve();_n.flags|=n,s.memoizedState=ei(1|e,{destroy:void 0},t,i===void 0?null:i)}function gu(n,e,t,i){var s=$n();i=i===void 0?null:i;var o=s.memoizedState.inst;Gn!==null&&i!==null&&cs(i,Gn.memoizedState.deps)?s.memoizedState=ei(e,o,t,i):(_n.flags|=n,s.memoizedState=ei(1|e,o,t,i))}function om(n,e){pu(8390656,8,n,e)}function bs(n,e){gu(2048,8,n,e)}function By(n){_n.flags|=4;var e=_n.updateQueue;if(e===null)e=mu(),_n.updateQueue=e,e.events=[n];else{var t=e.events;t===null?e.events=[n]:t.push(n)}}function cm(n){var e=$n().memoizedState;return By({ref:e,nextImpl:n}),function(){if((On&2)!==0)throw Error(r(440));return e.impl.apply(void 0,arguments)}}function fm(n,e){return gu(4,2,n,e)}function mm(n,e){return gu(4,4,n,e)}function dm(n,e){if(typeof e=="function"){n=n();var t=e(n);return function(){typeof t=="function"?t():e(null)}}if(e!=null)return n=n(),e.current=n,function(){e.current=null}}function hm(n,e,t){t=t!=null?t.concat([n]):null,gu(4,4,dm.bind(null,e,n),t)}function Es(){}function pm(n,e){var t=$n();e=e===void 0?null:e;var i=t.memoizedState;return e!==null&&cs(e,i[1])?i[0]:(t.memoizedState=[n,e],n)}function gm(n,e){var t=$n();e=e===void 0?null:e;var i=t.memoizedState;if(e!==null&&cs(e,i[1]))return i[0];if(i=n(),vl){Ee(!0);try{n()}finally{Ee(!1)}}return t.memoizedState=[i,e],i}function xs(n,e,t){return t===void 0||(bt&1073741824)!==0&&(zn&261930)===0?n.memoizedState=e:(n.memoizedState=t,n=yd(),_n.lanes|=n,Qt|=n,t)}function ym(n,e,t,i){return De(t,e)?t:$l.current!==null?(n=xs(n,t,i),De(n,e)||(ee=!0),n):(bt&42)===0||(bt&1073741824)!==0&&(zn&261930)===0?(ee=!0,n.memoizedState=t):(n=yd(),_n.lanes|=n,Qt|=n,e)}function _m(n,e,t,i,s){var o=Q.p;Q.p=o!==0&&8>o?o:8;var g=L.T,v={};L.T=v,ks(n,!1,e,t);try{var S=s(),N=L.S;if(N!==null&&N(v,S),S!==null&&typeof S=="object"&&typeof S.then=="function"){var G=Dy(S,i);Ki(n,e,G,Ge(n))}else Ki(n,e,i,Ge(n))}catch(V){Ki(n,e,{then:function(){},status:"rejected",reason:V},Ge())}finally{Q.p=o,g!==null&&v.types!==null&&(g.types=v.types),L.T=g}}function Gy(){}function Ts(n,e,t,i){if(n.tag!==5)throw Error(r(476));var s=vm(n).queue;_m(n,s,e,sn,t===null?Gy:function(){return bm(n),t(i)})}function vm(n){var e=n.memoizedState;if(e!==null)return e;e={memoizedState:sn,baseState:sn,baseQueue:null,queue:{pending:null,lanes:0,dispatch:null,lastRenderedReducer:Et,lastRenderedState:sn},next:null};var t={};return e.next={memoizedState:t,baseState:t,baseQueue:null,queue:{pending:null,lanes:0,dispatch:null,lastRenderedReducer:Et,lastRenderedState:t},next:null},n.memoizedState=e,n=n.alternate,n!==null&&(n.memoizedState=e),e}function bm(n){var e=vm(n);e.next===null&&(e=n.alternate.memoizedState),Ki(n,e.next.queue,{},Ge())}function Ss(){return ce(ma)}function Em(){return $n().memoizedState}function xm(){return $n().memoizedState}function Iy(n){for(var e=n.return;e!==null;){switch(e.tag){case 24:case 3:var t=Ge();n=Xt(t);var i=Ht(e,n,t);i!==null&&(Re(i,e,t),Vi(i,e,t)),e={cache:Pr()},n.payload=e;return}e=e.return}}function Xy(n,e,t){var i=Ge();t={lane:i,revertLane:0,gesture:null,action:t,hasEagerState:!1,eagerState:null,next:null},yu(n)?Sm(e,t):(t=jr(n,e,t,i),t!==null&&(Re(t,n,i),km(t,e,i)))}function Tm(n,e,t){var i=Ge();Ki(n,e,t,i)}function Ki(n,e,t,i){var s={lane:i,revertLane:0,gesture:null,action:t,hasEagerState:!1,eagerState:null,next:null};if(yu(n))Sm(e,s);else{var o=n.alternate;if(n.lanes===0&&(o===null||o.lanes===0)&&(o=e.lastRenderedReducer,o!==null))try{var g=e.lastRenderedState,v=o(g,t);if(s.hasEagerState=!0,s.eagerState=v,De(v,g))return Wa(n,e,s,0),jn===null&&Ja(),!1}catch{}finally{}if(t=jr(n,e,s,i),t!==null)return Re(t,n,i),km(t,e,i),!0}return!1}function ks(n,e,t,i){if(i={lane:2,revertLane:lo(),gesture:null,action:i,hasEagerState:!1,eagerState:null,next:null},yu(n)){if(e)throw Error(r(479))}else e=jr(n,t,i,2),e!==null&&Re(e,n,2)}function yu(n){var e=n.alternate;return n===_n||e!==null&&e===_n}function Sm(n,e){Pl=cu=!0;var t=n.pending;t===null?e.next=e:(e.next=t.next,t.next=e),n.pending=e}function km(n,e,t){if((t&4194048)!==0){var i=e.lanes;i&=n.pendingLanes,t|=i,e.lanes=t,wc(n,t)}}var Ji={readContext:ce,use:du,useCallback:Kn,useContext:Kn,useEffect:Kn,useImperativeHandle:Kn,useLayoutEffect:Kn,useInsertionEffect:Kn,useMemo:Kn,useReducer:Kn,useRef:Kn,useState:Kn,useDebugValue:Kn,useDeferredValue:Kn,useTransition:Kn,useSyncExternalStore:Kn,useId:Kn,useHostTransitionStatus:Kn,useFormState:Kn,useActionState:Kn,useOptimistic:Kn,useMemoCache:Kn,useCacheRefresh:Kn};Ji.useEffectEvent=Kn;var Am={readContext:ce,use:du,useCallback:function(n,e){return ve().memoizedState=[n,e===void 0?null:e],n},useContext:ce,useEffect:om,useImperativeHandle:function(n,e,t){t=t!=null?t.concat([n]):null,pu(4194308,4,dm.bind(null,e,n),t)},useLayoutEffect:function(n,e){return pu(4194308,4,n,e)},useInsertionEffect:function(n,e){pu(4,2,n,e)},useMemo:function(n,e){var t=ve();e=e===void 0?null:e;var i=n();if(vl){Ee(!0);try{n()}finally{Ee(!1)}}return t.memoizedState=[i,e],i},useReducer:function(n,e,t){var i=ve();if(t!==void 0){var s=t(e);if(vl){Ee(!0);try{t(e)}finally{Ee(!1)}}}else s=e;return i.memoizedState=i.baseState=s,n={pending:null,lanes:0,dispatch:null,lastRenderedReducer:n,lastRenderedState:s},i.queue=n,n=n.dispatch=Xy.bind(null,_n,n),[i.memoizedState,n]},useRef:function(n){var e=ve();return n={current:n},e.memoizedState=n},useState:function(n){n=_s(n);var e=n.queue,t=Tm.bind(null,_n,e);return e.dispatch=t,[n.memoizedState,t]},useDebugValue:Es,useDeferredValue:function(n,e){var t=ve();return xs(t,n,e)},useTransition:function(){var n=_s(!1);return n=_m.bind(null,_n,n.queue,!0,!1),ve().memoizedState=n,[!1,n]},useSyncExternalStore:function(n,e,t){var i=_n,s=ve();if(wn){if(t===void 0)throw Error(r(407));t=t()}else{if(t=e(),jn===null)throw Error(r(349));(zn&127)!==0||Ff(i,e,t)}s.memoizedState=t;var o={value:t,getSnapshot:e};return s.queue=o,om(Kf.bind(null,i,o,n),[n]),i.flags|=2048,ei(9,{destroy:void 0},Zf.bind(null,i,o,t,e),null),t},useId:function(){var n=ve(),e=jn.identifierPrefix;if(wn){var t=at,i=it;t=(i&~(1<<32-Hn(i)-1)).toString(32)+t,e="_"+e+"R_"+t,t=fu++,0<t&&(e+="H"+t.toString(32)),e+="_"}else t=Oy++,e="_"+e+"r_"+t.toString(32)+"_";return n.memoizedState=e},useHostTransitionStatus:Ss,useFormState:im,useActionState:im,useOptimistic:function(n){var e=ve();e.memoizedState=e.baseState=n;var t={pending:null,lanes:0,dispatch:null,lastRenderedReducer:null,lastRenderedState:null};return e.queue=t,e=ks.bind(null,_n,!0,t),t.dispatch=e,[n,e]},useMemoCache:ps,useCacheRefresh:function(){return ve().memoizedState=Iy.bind(null,_n)},useEffectEvent:function(n){var e=ve(),t={impl:n};return e.memoizedState=t,function(){if((On&2)!==0)throw Error(r(440));return t.impl.apply(void 0,arguments)}}},As={readContext:ce,use:du,useCallback:pm,useContext:ce,useEffect:bs,useImperativeHandle:hm,useInsertionEffect:fm,useLayoutEffect:mm,useMemo:gm,useReducer:hu,useRef:sm,useState:function(){return hu(Et)},useDebugValue:Es,useDeferredValue:function(n,e){var t=$n();return ym(t,Gn.memoizedState,n,e)},useTransition:function(){var n=hu(Et)[0],e=$n().memoizedState;return[typeof n=="boolean"?n:Zi(n),e]},useSyncExternalStore:Qf,useId:Em,useHostTransitionStatus:Ss,useFormState:am,useActionState:am,useOptimistic:function(n,e){var t=$n();return $f(t,Gn,n,e)},useMemoCache:ps,useCacheRefresh:xm};As.useEffectEvent=cm;var zm={readContext:ce,use:du,useCallback:pm,useContext:ce,useEffect:bs,useImperativeHandle:hm,useInsertionEffect:fm,useLayoutEffect:mm,useMemo:gm,useReducer:ys,useRef:sm,useState:function(){return ys(Et)},useDebugValue:Es,useDeferredValue:function(n,e){var t=$n();return Gn===null?xs(t,n,e):ym(t,Gn.memoizedState,n,e)},useTransition:function(){var n=ys(Et)[0],e=$n().memoizedState;return[typeof n=="boolean"?n:Zi(n),e]},useSyncExternalStore:Qf,useId:Em,useHostTransitionStatus:Ss,useFormState:rm,useActionState:rm,useOptimistic:function(n,e){var t=$n();return Gn!==null?$f(t,Gn,n,e):(t.baseState=n,[n,t.queue.dispatch])},useMemoCache:ps,useCacheRefresh:xm};zm.useEffectEvent=cm;function zs(n,e,t,i){e=n.memoizedState,t=t(i,e),t=t==null?e:y({},e,t),n.memoizedState=t,n.lanes===0&&(n.updateQueue.baseState=t)}var Rs={enqueueSetState:function(n,e,t){n=n._reactInternals;var i=Ge(),s=Xt(i);s.payload=e,t!=null&&(s.callback=t),e=Ht(n,s,i),e!==null&&(Re(e,n,i),Vi(e,n,i))},enqueueReplaceState:function(n,e,t){n=n._reactInternals;var i=Ge(),s=Xt(i);s.tag=1,s.payload=e,t!=null&&(s.callback=t),e=Ht(n,s,i),e!==null&&(Re(e,n,i),Vi(e,n,i))},enqueueForceUpdate:function(n,e){n=n._reactInternals;var t=Ge(),i=Xt(t);i.tag=2,e!=null&&(i.callback=e),e=Ht(n,i,t),e!==null&&(Re(e,n,t),Vi(e,n,t))}};function Rm(n,e,t,i,s,o,g){return n=n.stateNode,typeof n.shouldComponentUpdate=="function"?n.shouldComponentUpdate(i,o,g):e.prototype&&e.prototype.isPureReactComponent?!Ui(t,i)||!Ui(s,o):!0}function wm(n,e,t,i){n=e.state,typeof e.componentWillReceiveProps=="function"&&e.componentWillReceiveProps(t,i),typeof e.UNSAFE_componentWillReceiveProps=="function"&&e.UNSAFE_componentWillReceiveProps(t,i),e.state!==n&&Rs.enqueueReplaceState(e,e.state,null)}function bl(n,e){var t=e;if("ref"in e){t={};for(var i in e)i!=="ref"&&(t[i]=e[i])}if(n=n.defaultProps){t===e&&(t=y({},t));for(var s in n)t[s]===void 0&&(t[s]=n[s])}return t}function Cm(n){Ka(n)}function Nm(n){console.error(n)}function Dm(n){Ka(n)}function _u(n,e){try{var t=n.onUncaughtError;t(e.value,{componentStack:e.stack})}catch(i){setTimeout(function(){throw i})}}function Om(n,e,t){try{var i=n.onCaughtError;i(t.value,{componentStack:t.stack,errorBoundary:e.tag===1?e.stateNode:null})}catch(s){setTimeout(function(){throw s})}}function ws(n,e,t){return t=Xt(t),t.tag=3,t.payload={element:null},t.callback=function(){_u(n,e)},t}function Mm(n){return n=Xt(n),n.tag=3,n}function Lm(n,e,t,i){var s=t.type.getDerivedStateFromError;if(typeof s=="function"){var o=i.value;n.payload=function(){return s(o)},n.callback=function(){Om(e,t,i)}}var g=t.stateNode;g!==null&&typeof g.componentDidCatch=="function"&&(n.callback=function(){Om(e,t,i),typeof s!="function"&&(Ft===null?Ft=new Set([this]):Ft.add(this));var v=i.stack;this.componentDidCatch(i.value,{componentStack:v!==null?v:""})})}function Hy(n,e,t,i,s){if(t.flags|=32768,i!==null&&typeof i=="object"&&typeof i.then=="function"){if(e=t.alternate,e!==null&&Fl(e,t,s,!0),t=Me.current,t!==null){switch(t.tag){case 31:case 13:return Ke===null?Cu():t.alternate===null&&Jn===0&&(Jn=3),t.flags&=-257,t.flags|=65536,t.lanes=s,i===au?t.flags|=16384:(e=t.updateQueue,e===null?t.updateQueue=new Set([i]):e.add(i),no(n,i,s)),!1;case 22:return t.flags|=65536,i===au?t.flags|=16384:(e=t.updateQueue,e===null?(e={transitions:null,markerInstances:null,retryQueue:new Set([i])},t.updateQueue=e):(t=e.retryQueue,t===null?e.retryQueue=new Set([i]):t.add(i)),no(n,i,s)),!1}throw Error(r(435,t.tag))}return no(n,i,s),Cu(),!1}if(wn)return e=Me.current,e!==null?((e.flags&65536)===0&&(e.flags|=256),e.flags|=65536,e.lanes=s,i!==Zr&&(n=Error(r(422),{cause:i}),Ii(Ye(n,t)))):(i!==Zr&&(e=Error(r(423),{cause:i}),Ii(Ye(e,t))),n=n.current.alternate,n.flags|=65536,s&=-s,n.lanes|=s,i=Ye(i,t),s=ws(n.stateNode,i,s),as(n,s),Jn!==4&&(Jn=2)),!1;var o=Error(r(520),{cause:i});if(o=Ye(o,t),ia===null?ia=[o]:ia.push(o),Jn!==4&&(Jn=2),e===null)return!0;i=Ye(i,t),t=e;do{switch(t.tag){case 3:return t.flags|=65536,n=s&-s,t.lanes|=n,n=ws(t.stateNode,i,n),as(t,n),!1;case 1:if(e=t.type,o=t.stateNode,(t.flags&128)===0&&(typeof e.getDerivedStateFromError=="function"||o!==null&&typeof o.componentDidCatch=="function"&&(Ft===null||!Ft.has(o))))return t.flags|=65536,s&=-s,t.lanes|=s,s=Mm(s),Lm(s,n,t,i),as(t,s),!1}t=t.return}while(t!==null);return!1}var Cs=Error(r(461)),ee=!1;function fe(n,e,t,i){e.child=n===null?If(e,null,t,i):_l(e,n.child,t,i)}function Um(n,e,t,i,s){t=t.render;var o=e.ref;if("ref"in i){var g={};for(var v in i)v!=="ref"&&(g[v]=i[v])}else g=i;return hl(e),i=fs(n,e,t,g,o,s),v=ms(),n!==null&&!ee?(ds(n,e,s),xt(n,e,s)):(wn&&v&&Qr(e),e.flags|=1,fe(n,e,i,s),e.child)}function Bm(n,e,t,i,s){if(n===null){var o=t.type;return typeof o=="function"&&!qr(o)&&o.defaultProps===void 0&&t.compare===null?(e.tag=15,e.type=o,Gm(n,e,o,i,s)):(n=Pa(t.type,null,i,e,e.mode,s),n.ref=e.ref,n.return=e,e.child=n)}if(o=n.child,!Gs(n,s)){var g=o.memoizedProps;if(t=t.compare,t=t!==null?t:Ui,t(g,i)&&n.ref===e.ref)return xt(n,e,s)}return e.flags|=1,n=gt(o,i),n.ref=e.ref,n.return=e,e.child=n}function Gm(n,e,t,i,s){if(n!==null){var o=n.memoizedProps;if(Ui(o,i)&&n.ref===e.ref)if(ee=!1,e.pendingProps=i=o,Gs(n,s))(n.flags&131072)!==0&&(ee=!0);else return e.lanes=n.lanes,xt(n,e,s)}return Ns(n,e,t,i,s)}function Im(n,e,t,i){var s=i.children,o=n!==null?n.memoizedState:null;if(n===null&&e.stateNode===null&&(e.stateNode={_visibility:1,_pendingMarkers:null,_retryCache:null,_transitions:null}),i.mode==="hidden"){if((e.flags&128)!==0){if(o=o!==null?o.baseLanes|t:t,n!==null){for(i=e.child=n.child,s=0;i!==null;)s=s|i.lanes|i.childLanes,i=i.sibling;i=s&~o}else i=0,e.child=null;return Xm(n,e,o,t,i)}if((t&536870912)!==0)e.memoizedState={baseLanes:0,cachePool:null},n!==null&&lu(e,o!==null?o.cachePool:null),o!==null?jf(e,o):rs(),qf(e);else return i=e.lanes=536870912,Xm(n,e,o!==null?o.baseLanes|t:t,t,i)}else o!==null?(lu(e,o.cachePool),jf(e,o),qt(),e.memoizedState=null):(n!==null&&lu(e,null),rs(),qt());return fe(n,e,s,t),e.child}function Wi(n,e){return n!==null&&n.tag===22||e.stateNode!==null||(e.stateNode={_visibility:1,_pendingMarkers:null,_retryCache:null,_transitions:null}),e.sibling}function Xm(n,e,t,i,s){var o=es();return o=o===null?null:{parent:Pn._currentValue,pool:o},e.memoizedState={baseLanes:t,cachePool:o},n!==null&&lu(e,null),rs(),qf(e),n!==null&&Fl(n,e,i,!0),e.childLanes=s,null}function vu(n,e){return e=Eu({mode:e.mode,children:e.children},n.mode),e.ref=n.ref,n.child=e,e.return=n,e}function Hm(n,e,t){return _l(e,n.child,null,t),n=vu(e,e.pendingProps),n.flags|=2,Le(e),e.memoizedState=null,n}function jy(n,e,t){var i=e.pendingProps,s=(e.flags&128)!==0;if(e.flags&=-129,n===null){if(wn){if(i.mode==="hidden")return n=vu(e,i),e.lanes=536870912,Wi(null,n);if(os(e),(n=Yn)?(n=Pd(n,Ze),n=n!==null&&n.data==="&"?n:null,n!==null&&(e.memoizedState={dehydrated:n,treeContext:Lt!==null?{id:it,overflow:at}:null,retryLane:536870912,hydrationErrors:null},t=Sf(n),t.return=e,e.child=t,oe=e,Yn=null)):n=null,n===null)throw Bt(e);return e.lanes=536870912,null}return vu(e,i)}var o=n.memoizedState;if(o!==null){var g=o.dehydrated;if(os(e),s)if(e.flags&256)e.flags&=-257,e=Hm(n,e,t);else if(e.memoizedState!==null)e.child=n.child,e.flags|=128,e=null;else throw Error(r(558));else if(ee||Fl(n,e,t,!1),s=(t&n.childLanes)!==0,ee||s){if(i=jn,i!==null&&(g=Cc(i,t),g!==0&&g!==o.retryLane))throw o.retryLane=g,cl(n,g),Re(i,n,g),Cs;Cu(),e=Hm(n,e,t)}else n=o.treeContext,Yn=Je(g.nextSibling),oe=e,wn=!0,Ut=null,Ze=!1,n!==null&&zf(e,n),e=vu(e,i),e.flags|=4096;return e}return n=gt(n.child,{mode:i.mode,children:i.children}),n.ref=e.ref,e.child=n,n.return=e,n}function bu(n,e){var t=e.ref;if(t===null)n!==null&&n.ref!==null&&(e.flags|=4194816);else{if(typeof t!="function"&&typeof t!="object")throw Error(r(284));(n===null||n.ref!==t)&&(e.flags|=4194816)}}function Ns(n,e,t,i,s){return hl(e),t=fs(n,e,t,i,void 0,s),i=ms(),n!==null&&!ee?(ds(n,e,s),xt(n,e,s)):(wn&&i&&Qr(e),e.flags|=1,fe(n,e,t,s),e.child)}function jm(n,e,t,i,s,o){return hl(e),e.updateQueue=null,t=Yf(e,i,t,s),Vf(n),i=ms(),n!==null&&!ee?(ds(n,e,o),xt(n,e,o)):(wn&&i&&Qr(e),e.flags|=1,fe(n,e,t,o),e.child)}function qm(n,e,t,i,s){if(hl(e),e.stateNode===null){var o=ql,g=t.contextType;typeof g=="object"&&g!==null&&(o=ce(g)),o=new t(i,o),e.memoizedState=o.state!==null&&o.state!==void 0?o.state:null,o.updater=Rs,e.stateNode=o,o._reactInternals=e,o=e.stateNode,o.props=i,o.state=e.memoizedState,o.refs={},ls(e),g=t.contextType,o.context=typeof g=="object"&&g!==null?ce(g):ql,o.state=e.memoizedState,g=t.getDerivedStateFromProps,typeof g=="function"&&(zs(e,t,g,i),o.state=e.memoizedState),typeof t.getDerivedStateFromProps=="function"||typeof o.getSnapshotBeforeUpdate=="function"||typeof o.UNSAFE_componentWillMount!="function"&&typeof o.componentWillMount!="function"||(g=o.state,typeof o.componentWillMount=="function"&&o.componentWillMount(),typeof o.UNSAFE_componentWillMount=="function"&&o.UNSAFE_componentWillMount(),g!==o.state&&Rs.enqueueReplaceState(o,o.state,null),Qi(e,i,o,s),Yi(),o.state=e.memoizedState),typeof o.componentDidMount=="function"&&(e.flags|=4194308),i=!0}else if(n===null){o=e.stateNode;var v=e.memoizedProps,S=bl(t,v);o.props=S;var N=o.context,G=t.contextType;g=ql,typeof G=="object"&&G!==null&&(g=ce(G));var V=t.getDerivedStateFromProps;G=typeof V=="function"||typeof o.getSnapshotBeforeUpdate=="function",v=e.pendingProps!==v,G||typeof o.UNSAFE_componentWillReceiveProps!="function"&&typeof o.componentWillReceiveProps!="function"||(v||N!==g)&&wm(e,o,i,g),It=!1;var M=e.memoizedState;o.state=M,Qi(e,i,o,s),Yi(),N=e.memoizedState,v||M!==N||It?(typeof V=="function"&&(zs(e,t,V,i),N=e.memoizedState),(S=It||Rm(e,t,S,i,M,N,g))?(G||typeof o.UNSAFE_componentWillMount!="function"&&typeof o.componentWillMount!="function"||(typeof o.componentWillMount=="function"&&o.componentWillMount(),typeof o.UNSAFE_componentWillMount=="function"&&o.UNSAFE_componentWillMount()),typeof o.componentDidMount=="function"&&(e.flags|=4194308)):(typeof o.componentDidMount=="function"&&(e.flags|=4194308),e.memoizedProps=i,e.memoizedState=N),o.props=i,o.state=N,o.context=g,i=S):(typeof o.componentDidMount=="function"&&(e.flags|=4194308),i=!1)}else{o=e.stateNode,is(n,e),g=e.memoizedProps,G=bl(t,g),o.props=G,V=e.pendingProps,M=o.context,N=t.contextType,S=ql,typeof N=="object"&&N!==null&&(S=ce(N)),v=t.getDerivedStateFromProps,(N=typeof v=="function"||typeof o.getSnapshotBeforeUpdate=="function")||typeof o.UNSAFE_componentWillReceiveProps!="function"&&typeof o.componentWillReceiveProps!="function"||(g!==V||M!==S)&&wm(e,o,i,S),It=!1,M=e.memoizedState,o.state=M,Qi(e,i,o,s),Yi();var U=e.memoizedState;g!==V||M!==U||It||n!==null&&n.dependencies!==null&&eu(n.dependencies)?(typeof v=="function"&&(zs(e,t,v,i),U=e.memoizedState),(G=It||Rm(e,t,G,i,M,U,S)||n!==null&&n.dependencies!==null&&eu(n.dependencies))?(N||typeof o.UNSAFE_componentWillUpdate!="function"&&typeof o.componentWillUpdate!="function"||(typeof o.componentWillUpdate=="function"&&o.componentWillUpdate(i,U,S),typeof o.UNSAFE_componentWillUpdate=="function"&&o.UNSAFE_componentWillUpdate(i,U,S)),typeof o.componentDidUpdate=="function"&&(e.flags|=4),typeof o.getSnapshotBeforeUpdate=="function"&&(e.flags|=1024)):(typeof o.componentDidUpdate!="function"||g===n.memoizedProps&&M===n.memoizedState||(e.flags|=4),typeof o.getSnapshotBeforeUpdate!="function"||g===n.memoizedProps&&M===n.memoizedState||(e.flags|=1024),e.memoizedProps=i,e.memoizedState=U),o.props=i,o.state=U,o.context=S,i=G):(typeof o.componentDidUpdate!="function"||g===n.memoizedProps&&M===n.memoizedState||(e.flags|=4),typeof o.getSnapshotBeforeUpdate!="function"||g===n.memoizedProps&&M===n.memoizedState||(e.flags|=1024),i=!1)}return o=i,bu(n,e),i=(e.flags&128)!==0,o||i?(o=e.stateNode,t=i&&typeof t.getDerivedStateFromError!="function"?null:o.render(),e.flags|=1,n!==null&&i?(e.child=_l(e,n.child,null,s),e.child=_l(e,null,t,s)):fe(n,e,t,s),e.memoizedState=o.state,n=e.child):n=xt(n,e,s),n}function Vm(n,e,t,i){return ml(),e.flags|=256,fe(n,e,t,i),e.child}var Ds={dehydrated:null,treeContext:null,retryLane:0,hydrationErrors:null};function Os(n){return{baseLanes:n,cachePool:Of()}}function Ms(n,e,t){return n=n!==null?n.childLanes&~t:0,e&&(n|=Be),n}function Ym(n,e,t){var i=e.pendingProps,s=!1,o=(e.flags&128)!==0,g;if((g=o)||(g=n!==null&&n.memoizedState===null?!1:(Wn.current&2)!==0),g&&(s=!0,e.flags&=-129),g=(e.flags&32)!==0,e.flags&=-33,n===null){if(wn){if(s?jt(e):qt(),(n=Yn)?(n=Pd(n,Ze),n=n!==null&&n.data!=="&"?n:null,n!==null&&(e.memoizedState={dehydrated:n,treeContext:Lt!==null?{id:it,overflow:at}:null,retryLane:536870912,hydrationErrors:null},t=Sf(n),t.return=e,e.child=t,oe=e,Yn=null)):n=null,n===null)throw Bt(e);return yo(n)?e.lanes=32:e.lanes=536870912,null}var v=i.children;return i=i.fallback,s?(qt(),s=e.mode,v=Eu({mode:"hidden",children:v},s),i=fl(i,s,t,null),v.return=e,i.return=e,v.sibling=i,e.child=v,i=e.child,i.memoizedState=Os(t),i.childLanes=Ms(n,g,t),e.memoizedState=Ds,Wi(null,i)):(jt(e),Ls(e,v))}var S=n.memoizedState;if(S!==null&&(v=S.dehydrated,v!==null)){if(o)e.flags&256?(jt(e),e.flags&=-257,e=Us(n,e,t)):e.memoizedState!==null?(qt(),e.child=n.child,e.flags|=128,e=null):(qt(),v=i.fallback,s=e.mode,i=Eu({mode:"visible",children:i.children},s),v=fl(v,s,t,null),v.flags|=2,i.return=e,v.return=e,i.sibling=v,e.child=i,_l(e,n.child,null,t),i=e.child,i.memoizedState=Os(t),i.childLanes=Ms(n,g,t),e.memoizedState=Ds,e=Wi(null,i));else if(jt(e),yo(v)){if(g=v.nextSibling&&v.nextSibling.dataset,g)var N=g.dgst;g=N,i=Error(r(419)),i.stack="",i.digest=g,Ii({value:i,source:null,stack:null}),e=Us(n,e,t)}else if(ee||Fl(n,e,t,!1),g=(t&n.childLanes)!==0,ee||g){if(g=jn,g!==null&&(i=Cc(g,t),i!==0&&i!==S.retryLane))throw S.retryLane=i,cl(n,i),Re(g,n,i),Cs;go(v)||Cu(),e=Us(n,e,t)}else go(v)?(e.flags|=192,e.child=n.child,e=null):(n=S.treeContext,Yn=Je(v.nextSibling),oe=e,wn=!0,Ut=null,Ze=!1,n!==null&&zf(e,n),e=Ls(e,i.children),e.flags|=4096);return e}return s?(qt(),v=i.fallback,s=e.mode,S=n.child,N=S.sibling,i=gt(S,{mode:"hidden",children:i.children}),i.subtreeFlags=S.subtreeFlags&65011712,N!==null?v=gt(N,v):(v=fl(v,s,t,null),v.flags|=2),v.return=e,i.return=e,i.sibling=v,e.child=i,Wi(null,i),i=e.child,v=n.child.memoizedState,v===null?v=Os(t):(s=v.cachePool,s!==null?(S=Pn._currentValue,s=s.parent!==S?{parent:S,pool:S}:s):s=Of(),v={baseLanes:v.baseLanes|t,cachePool:s}),i.memoizedState=v,i.childLanes=Ms(n,g,t),e.memoizedState=Ds,Wi(n.child,i)):(jt(e),t=n.child,n=t.sibling,t=gt(t,{mode:"visible",children:i.children}),t.return=e,t.sibling=null,n!==null&&(g=e.deletions,g===null?(e.deletions=[n],e.flags|=16):g.push(n)),e.child=t,e.memoizedState=null,t)}function Ls(n,e){return e=Eu({mode:"visible",children:e},n.mode),e.return=n,n.child=e}function Eu(n,e){return n=Oe(22,n,null,e),n.lanes=0,n}function Us(n,e,t){return _l(e,n.child,null,t),n=Ls(e,e.pendingProps.children),n.flags|=2,e.memoizedState=null,n}function Qm(n,e,t){n.lanes|=e;var i=n.alternate;i!==null&&(i.lanes|=e),Wr(n.return,e,t)}function Bs(n,e,t,i,s,o){var g=n.memoizedState;g===null?n.memoizedState={isBackwards:e,rendering:null,renderingStartTime:0,last:i,tail:t,tailMode:s,treeForkCount:o}:(g.isBackwards=e,g.rendering=null,g.renderingStartTime=0,g.last=i,g.tail=t,g.tailMode=s,g.treeForkCount=o)}function Fm(n,e,t){var i=e.pendingProps,s=i.revealOrder,o=i.tail;i=i.children;var g=Wn.current,v=(g&2)!==0;if(v?(g=g&1|2,e.flags|=128):g&=1,x(Wn,g),fe(n,e,i,t),i=wn?Gi:0,!v&&n!==null&&(n.flags&128)!==0)n:for(n=e.child;n!==null;){if(n.tag===13)n.memoizedState!==null&&Qm(n,t,e);else if(n.tag===19)Qm(n,t,e);else if(n.child!==null){n.child.return=n,n=n.child;continue}if(n===e)break n;for(;n.sibling===null;){if(n.return===null||n.return===e)break n;n=n.return}n.sibling.return=n.return,n=n.sibling}switch(s){case"forwards":for(t=e.child,s=null;t!==null;)n=t.alternate,n!==null&&ou(n)===null&&(s=t),t=t.sibling;t=s,t===null?(s=e.child,e.child=null):(s=t.sibling,t.sibling=null),Bs(e,!1,s,t,o,i);break;case"backwards":case"unstable_legacy-backwards":for(t=null,s=e.child,e.child=null;s!==null;){if(n=s.alternate,n!==null&&ou(n)===null){e.child=s;break}n=s.sibling,s.sibling=t,t=s,s=n}Bs(e,!0,t,null,o,i);break;case"together":Bs(e,!1,null,null,void 0,i);break;default:e.memoizedState=null}return e.child}function xt(n,e,t){if(n!==null&&(e.dependencies=n.dependencies),Qt|=e.lanes,(t&e.childLanes)===0)if(n!==null){if(Fl(n,e,t,!1),(t&e.childLanes)===0)return null}else return null;if(n!==null&&e.child!==n.child)throw Error(r(153));if(e.child!==null){for(n=e.child,t=gt(n,n.pendingProps),e.child=t,t.return=e;n.sibling!==null;)n=n.sibling,t=t.sibling=gt(n,n.pendingProps),t.return=e;t.sibling=null}return e.child}function Gs(n,e){return(n.lanes&e)!==0?!0:(n=n.dependencies,!!(n!==null&&eu(n)))}function qy(n,e,t){switch(e.tag){case 3:Fn(e,e.stateNode.containerInfo),Gt(e,Pn,n.memoizedState.cache),ml();break;case 27:case 5:He(e);break;case 4:Fn(e,e.stateNode.containerInfo);break;case 10:Gt(e,e.type,e.memoizedProps.value);break;case 31:if(e.memoizedState!==null)return e.flags|=128,os(e),null;break;case 13:var i=e.memoizedState;if(i!==null)return i.dehydrated!==null?(jt(e),e.flags|=128,null):(t&e.child.childLanes)!==0?Ym(n,e,t):(jt(e),n=xt(n,e,t),n!==null?n.sibling:null);jt(e);break;case 19:var s=(n.flags&128)!==0;if(i=(t&e.childLanes)!==0,i||(Fl(n,e,t,!1),i=(t&e.childLanes)!==0),s){if(i)return Fm(n,e,t);e.flags|=128}if(s=e.memoizedState,s!==null&&(s.rendering=null,s.tail=null,s.lastEffect=null),x(Wn,Wn.current),i)break;return null;case 22:return e.lanes=0,Im(n,e,t,e.pendingProps);case 24:Gt(e,Pn,n.memoizedState.cache)}return xt(n,e,t)}function Zm(n,e,t){if(n!==null)if(n.memoizedProps!==e.pendingProps)ee=!0;else{if(!Gs(n,t)&&(e.flags&128)===0)return ee=!1,qy(n,e,t);ee=(n.flags&131072)!==0}else ee=!1,wn&&(e.flags&1048576)!==0&&Af(e,Gi,e.index);switch(e.lanes=0,e.tag){case 16:n:{var i=e.pendingProps;if(n=gl(e.elementType),e.type=n,typeof n=="function")qr(n)?(i=bl(n,i),e.tag=1,e=qm(null,e,n,i,t)):(e.tag=0,e=Ns(null,e,n,i,t));else{if(n!=null){var s=n.$$typeof;if(s===on){e.tag=11,e=Um(null,e,n,i,t);break n}else if(s===D){e.tag=14,e=Bm(null,e,n,i,t);break n}}throw e=ln(n)||n,Error(r(306,e,""))}}return e;case 0:return Ns(n,e,e.type,e.pendingProps,t);case 1:return i=e.type,s=bl(i,e.pendingProps),qm(n,e,i,s,t);case 3:n:{if(Fn(e,e.stateNode.containerInfo),n===null)throw Error(r(387));i=e.pendingProps;var o=e.memoizedState;s=o.element,is(n,e),Qi(e,i,null,t);var g=e.memoizedState;if(i=g.cache,Gt(e,Pn,i),i!==o.cache&&$r(e,[Pn],t,!0),Yi(),i=g.element,o.isDehydrated)if(o={element:i,isDehydrated:!1,cache:g.cache},e.updateQueue.baseState=o,e.memoizedState=o,e.flags&256){e=Vm(n,e,i,t);break n}else if(i!==s){s=Ye(Error(r(424)),e),Ii(s),e=Vm(n,e,i,t);break n}else{switch(n=e.stateNode.containerInfo,n.nodeType){case 9:n=n.body;break;default:n=n.nodeName==="HTML"?n.ownerDocument.body:n}for(Yn=Je(n.firstChild),oe=e,wn=!0,Ut=null,Ze=!0,t=If(e,null,i,t),e.child=t;t;)t.flags=t.flags&-3|4096,t=t.sibling}else{if(ml(),i===s){e=xt(n,e,t);break n}fe(n,e,i,t)}e=e.child}return e;case 26:return bu(n,e),n===null?(t=ah(e.type,null,e.pendingProps,null))?e.memoizedState=t:wn||(t=e.type,n=e.pendingProps,i=Bu(cn.current).createElement(t),i[se]=e,i[xe]=n,me(i,t,n),ue(i),e.stateNode=i):e.memoizedState=ah(e.type,n.memoizedProps,e.pendingProps,n.memoizedState),null;case 27:return He(e),n===null&&wn&&(i=e.stateNode=th(e.type,e.pendingProps,cn.current),oe=e,Ze=!0,s=Yn,Wt(e.type)?(_o=s,Yn=Je(i.firstChild)):Yn=s),fe(n,e,e.pendingProps.children,t),bu(n,e),n===null&&(e.flags|=4194304),e.child;case 5:return n===null&&wn&&((s=i=Yn)&&(i=v_(i,e.type,e.pendingProps,Ze),i!==null?(e.stateNode=i,oe=e,Yn=Je(i.firstChild),Ze=!1,s=!0):s=!1),s||Bt(e)),He(e),s=e.type,o=e.pendingProps,g=n!==null?n.memoizedProps:null,i=o.children,mo(s,o)?i=null:g!==null&&mo(s,g)&&(e.flags|=32),e.memoizedState!==null&&(s=fs(n,e,My,null,null,t),ma._currentValue=s),bu(n,e),fe(n,e,i,t),e.child;case 6:return n===null&&wn&&((n=t=Yn)&&(t=b_(t,e.pendingProps,Ze),t!==null?(e.stateNode=t,oe=e,Yn=null,n=!0):n=!1),n||Bt(e)),null;case 13:return Ym(n,e,t);case 4:return Fn(e,e.stateNode.containerInfo),i=e.pendingProps,n===null?e.child=_l(e,null,i,t):fe(n,e,i,t),e.child;case 11:return Um(n,e,e.type,e.pendingProps,t);case 7:return fe(n,e,e.pendingProps,t),e.child;case 8:return fe(n,e,e.pendingProps.children,t),e.child;case 12:return fe(n,e,e.pendingProps.children,t),e.child;case 10:return i=e.pendingProps,Gt(e,e.type,i.value),fe(n,e,i.children,t),e.child;case 9:return s=e.type._context,i=e.pendingProps.children,hl(e),s=ce(s),i=i(s),e.flags|=1,fe(n,e,i,t),e.child;case 14:return Bm(n,e,e.type,e.pendingProps,t);case 15:return Gm(n,e,e.type,e.pendingProps,t);case 19:return Fm(n,e,t);case 31:return jy(n,e,t);case 22:return Im(n,e,t,e.pendingProps);case 24:return hl(e),i=ce(Pn),n===null?(s=es(),s===null&&(s=jn,o=Pr(),s.pooledCache=o,o.refCount++,o!==null&&(s.pooledCacheLanes|=t),s=o),e.memoizedState={parent:i,cache:s},ls(e),Gt(e,Pn,s)):((n.lanes&t)!==0&&(is(n,e),Qi(e,null,null,t),Yi()),s=n.memoizedState,o=e.memoizedState,s.parent!==i?(s={parent:i,cache:i},e.memoizedState=s,e.lanes===0&&(e.memoizedState=e.updateQueue.baseState=s),Gt(e,Pn,i)):(i=o.cache,Gt(e,Pn,i),i!==s.cache&&$r(e,[Pn],t,!0))),fe(n,e,e.pendingProps.children,t),e.child;case 29:throw e.pendingProps}throw Error(r(156,e.tag))}function Tt(n){n.flags|=4}function Is(n,e,t,i,s){if((e=(n.mode&32)!==0)&&(e=!1),e){if(n.flags|=16777216,(s&335544128)===s)if(n.stateNode.complete)n.flags|=8192;else if(Ed())n.flags|=8192;else throw yl=au,ts}else n.flags&=-16777217}function Km(n,e){if(e.type!=="stylesheet"||(e.state.loading&4)!==0)n.flags&=-16777217;else if(n.flags|=16777216,!ch(e))if(Ed())n.flags|=8192;else throw yl=au,ts}function xu(n,e){e!==null&&(n.flags|=4),n.flags&16384&&(e=n.tag!==22?zc():536870912,n.lanes|=e,ai|=e)}function $i(n,e){if(!wn)switch(n.tailMode){case"hidden":e=n.tail;for(var t=null;e!==null;)e.alternate!==null&&(t=e),e=e.sibling;t===null?n.tail=null:t.sibling=null;break;case"collapsed":t=n.tail;for(var i=null;t!==null;)t.alternate!==null&&(i=t),t=t.sibling;i===null?e||n.tail===null?n.tail=null:n.tail.sibling=null:i.sibling=null}}function Qn(n){var e=n.alternate!==null&&n.alternate.child===n.child,t=0,i=0;if(e)for(var s=n.child;s!==null;)t|=s.lanes|s.childLanes,i|=s.subtreeFlags&65011712,i|=s.flags&65011712,s.return=n,s=s.sibling;else for(s=n.child;s!==null;)t|=s.lanes|s.childLanes,i|=s.subtreeFlags,i|=s.flags,s.return=n,s=s.sibling;return n.subtreeFlags|=i,n.childLanes=t,e}function Vy(n,e,t){var i=e.pendingProps;switch(Fr(e),e.tag){case 16:case 15:case 0:case 11:case 7:case 8:case 12:case 9:case 14:return Qn(e),null;case 1:return Qn(e),null;case 3:return t=e.stateNode,i=null,n!==null&&(i=n.memoizedState.cache),e.memoizedState.cache!==i&&(e.flags|=2048),vt(Pn),Bn(),t.pendingContext&&(t.context=t.pendingContext,t.pendingContext=null),(n===null||n.child===null)&&(Ql(e)?Tt(e):n===null||n.memoizedState.isDehydrated&&(e.flags&256)===0||(e.flags|=1024,Kr())),Qn(e),null;case 26:var s=e.type,o=e.memoizedState;return n===null?(Tt(e),o!==null?(Qn(e),Km(e,o)):(Qn(e),Is(e,s,null,i,t))):o?o!==n.memoizedState?(Tt(e),Qn(e),Km(e,o)):(Qn(e),e.flags&=-16777217):(n=n.memoizedProps,n!==i&&Tt(e),Qn(e),Is(e,s,n,i,t)),null;case 27:if(ct(e),t=cn.current,s=e.type,n!==null&&e.stateNode!=null)n.memoizedProps!==i&&Tt(e);else{if(!i){if(e.stateNode===null)throw Error(r(166));return Qn(e),null}n=en.current,Ql(e)?Rf(e):(n=th(s,i,t),e.stateNode=n,Tt(e))}return Qn(e),null;case 5:if(ct(e),s=e.type,n!==null&&e.stateNode!=null)n.memoizedProps!==i&&Tt(e);else{if(!i){if(e.stateNode===null)throw Error(r(166));return Qn(e),null}if(o=en.current,Ql(e))Rf(e);else{var g=Bu(cn.current);switch(o){case 1:o=g.createElementNS("http://www.w3.org/2000/svg",s);break;case 2:o=g.createElementNS("http://www.w3.org/1998/Math/MathML",s);break;default:switch(s){case"svg":o=g.createElementNS("http://www.w3.org/2000/svg",s);break;case"math":o=g.createElementNS("http://www.w3.org/1998/Math/MathML",s);break;case"script":o=g.createElement("div"),o.innerHTML="<script><\/script>",o=o.removeChild(o.firstChild);break;case"select":o=typeof i.is=="string"?g.createElement("select",{is:i.is}):g.createElement("select"),i.multiple?o.multiple=!0:i.size&&(o.size=i.size);break;default:o=typeof i.is=="string"?g.createElement(s,{is:i.is}):g.createElement(s)}}o[se]=e,o[xe]=i;n:for(g=e.child;g!==null;){if(g.tag===5||g.tag===6)o.appendChild(g.stateNode);else if(g.tag!==4&&g.tag!==27&&g.child!==null){g.child.return=g,g=g.child;continue}if(g===e)break n;for(;g.sibling===null;){if(g.return===null||g.return===e)break n;g=g.return}g.sibling.return=g.return,g=g.sibling}e.stateNode=o;n:switch(me(o,s,i),s){case"button":case"input":case"select":case"textarea":i=!!i.autoFocus;break n;case"img":i=!0;break n;default:i=!1}i&&Tt(e)}}return Qn(e),Is(e,e.type,n===null?null:n.memoizedProps,e.pendingProps,t),null;case 6:if(n&&e.stateNode!=null)n.memoizedProps!==i&&Tt(e);else{if(typeof i!="string"&&e.stateNode===null)throw Error(r(166));if(n=cn.current,Ql(e)){if(n=e.stateNode,t=e.memoizedProps,i=null,s=oe,s!==null)switch(s.tag){case 27:case 5:i=s.memoizedProps}n[se]=e,n=!!(n.nodeValue===t||i!==null&&i.suppressHydrationWarning===!0||Yd(n.nodeValue,t)),n||Bt(e,!0)}else n=Bu(n).createTextNode(i),n[se]=e,e.stateNode=n}return Qn(e),null;case 31:if(t=e.memoizedState,n===null||n.memoizedState!==null){if(i=Ql(e),t!==null){if(n===null){if(!i)throw Error(r(318));if(n=e.memoizedState,n=n!==null?n.dehydrated:null,!n)throw Error(r(557));n[se]=e}else ml(),(e.flags&128)===0&&(e.memoizedState=null),e.flags|=4;Qn(e),n=!1}else t=Kr(),n!==null&&n.memoizedState!==null&&(n.memoizedState.hydrationErrors=t),n=!0;if(!n)return e.flags&256?(Le(e),e):(Le(e),null);if((e.flags&128)!==0)throw Error(r(558))}return Qn(e),null;case 13:if(i=e.memoizedState,n===null||n.memoizedState!==null&&n.memoizedState.dehydrated!==null){if(s=Ql(e),i!==null&&i.dehydrated!==null){if(n===null){if(!s)throw Error(r(318));if(s=e.memoizedState,s=s!==null?s.dehydrated:null,!s)throw Error(r(317));s[se]=e}else ml(),(e.flags&128)===0&&(e.memoizedState=null),e.flags|=4;Qn(e),s=!1}else s=Kr(),n!==null&&n.memoizedState!==null&&(n.memoizedState.hydrationErrors=s),s=!0;if(!s)return e.flags&256?(Le(e),e):(Le(e),null)}return Le(e),(e.flags&128)!==0?(e.lanes=t,e):(t=i!==null,n=n!==null&&n.memoizedState!==null,t&&(i=e.child,s=null,i.alternate!==null&&i.alternate.memoizedState!==null&&i.alternate.memoizedState.cachePool!==null&&(s=i.alternate.memoizedState.cachePool.pool),o=null,i.memoizedState!==null&&i.memoizedState.cachePool!==null&&(o=i.memoizedState.cachePool.pool),o!==s&&(i.flags|=2048)),t!==n&&t&&(e.child.flags|=8192),xu(e,e.updateQueue),Qn(e),null);case 4:return Bn(),n===null&&ro(e.stateNode.containerInfo),Qn(e),null;case 10:return vt(e.type),Qn(e),null;case 19:if(X(Wn),i=e.memoizedState,i===null)return Qn(e),null;if(s=(e.flags&128)!==0,o=i.rendering,o===null)if(s)$i(i,!1);else{if(Jn!==0||n!==null&&(n.flags&128)!==0)for(n=e.child;n!==null;){if(o=ou(n),o!==null){for(e.flags|=128,$i(i,!1),n=o.updateQueue,e.updateQueue=n,xu(e,n),e.subtreeFlags=0,n=t,t=e.child;t!==null;)Tf(t,n),t=t.sibling;return x(Wn,Wn.current&1|2),wn&&yt(e,i.treeForkCount),e.child}n=n.sibling}i.tail!==null&&ye()>zu&&(e.flags|=128,s=!0,$i(i,!1),e.lanes=4194304)}else{if(!s)if(n=ou(o),n!==null){if(e.flags|=128,s=!0,n=n.updateQueue,e.updateQueue=n,xu(e,n),$i(i,!0),i.tail===null&&i.tailMode==="hidden"&&!o.alternate&&!wn)return Qn(e),null}else 2*ye()-i.renderingStartTime>zu&&t!==536870912&&(e.flags|=128,s=!0,$i(i,!1),e.lanes=4194304);i.isBackwards?(o.sibling=e.child,e.child=o):(n=i.last,n!==null?n.sibling=o:e.child=o,i.last=o)}return i.tail!==null?(n=i.tail,i.rendering=n,i.tail=n.sibling,i.renderingStartTime=ye(),n.sibling=null,t=Wn.current,x(Wn,s?t&1|2:t&1),wn&&yt(e,i.treeForkCount),n):(Qn(e),null);case 22:case 23:return Le(e),ss(),i=e.memoizedState!==null,n!==null?n.memoizedState!==null!==i&&(e.flags|=8192):i&&(e.flags|=8192),i?(t&536870912)!==0&&(e.flags&128)===0&&(Qn(e),e.subtreeFlags&6&&(e.flags|=8192)):Qn(e),t=e.updateQueue,t!==null&&xu(e,t.retryQueue),t=null,n!==null&&n.memoizedState!==null&&n.memoizedState.cachePool!==null&&(t=n.memoizedState.cachePool.pool),i=null,e.memoizedState!==null&&e.memoizedState.cachePool!==null&&(i=e.memoizedState.cachePool.pool),i!==t&&(e.flags|=2048),n!==null&&X(pl),null;case 24:return t=null,n!==null&&(t=n.memoizedState.cache),e.memoizedState.cache!==t&&(e.flags|=2048),vt(Pn),Qn(e),null;case 25:return null;case 30:return null}throw Error(r(156,e.tag))}function Yy(n,e){switch(Fr(e),e.tag){case 1:return n=e.flags,n&65536?(e.flags=n&-65537|128,e):null;case 3:return vt(Pn),Bn(),n=e.flags,(n&65536)!==0&&(n&128)===0?(e.flags=n&-65537|128,e):null;case 26:case 27:case 5:return ct(e),null;case 31:if(e.memoizedState!==null){if(Le(e),e.alternate===null)throw Error(r(340));ml()}return n=e.flags,n&65536?(e.flags=n&-65537|128,e):null;case 13:if(Le(e),n=e.memoizedState,n!==null&&n.dehydrated!==null){if(e.alternate===null)throw Error(r(340));ml()}return n=e.flags,n&65536?(e.flags=n&-65537|128,e):null;case 19:return X(Wn),null;case 4:return Bn(),null;case 10:return vt(e.type),null;case 22:case 23:return Le(e),ss(),n!==null&&X(pl),n=e.flags,n&65536?(e.flags=n&-65537|128,e):null;case 24:return vt(Pn),null;case 25:return null;default:return null}}function Jm(n,e){switch(Fr(e),e.tag){case 3:vt(Pn),Bn();break;case 26:case 27:case 5:ct(e);break;case 4:Bn();break;case 31:e.memoizedState!==null&&Le(e);break;case 13:Le(e);break;case 19:X(Wn);break;case 10:vt(e.type);break;case 22:case 23:Le(e),ss(),n!==null&&X(pl);break;case 24:vt(Pn)}}function Pi(n,e){try{var t=e.updateQueue,i=t!==null?t.lastEffect:null;if(i!==null){var s=i.next;t=s;do{if((t.tag&n)===n){i=void 0;var o=t.create,g=t.inst;i=o(),g.destroy=i}t=t.next}while(t!==s)}}catch(v){Un(e,e.return,v)}}function Vt(n,e,t){try{var i=e.updateQueue,s=i!==null?i.lastEffect:null;if(s!==null){var o=s.next;i=o;do{if((i.tag&n)===n){var g=i.inst,v=g.destroy;if(v!==void 0){g.destroy=void 0,s=e;var S=t,N=v;try{N()}catch(G){Un(s,S,G)}}}i=i.next}while(i!==o)}}catch(G){Un(e,e.return,G)}}function Wm(n){var e=n.updateQueue;if(e!==null){var t=n.stateNode;try{Hf(e,t)}catch(i){Un(n,n.return,i)}}}function $m(n,e,t){t.props=bl(n.type,n.memoizedProps),t.state=n.memoizedState;try{t.componentWillUnmount()}catch(i){Un(n,e,i)}}function na(n,e){try{var t=n.ref;if(t!==null){switch(n.tag){case 26:case 27:case 5:var i=n.stateNode;break;case 30:i=n.stateNode;break;default:i=n.stateNode}typeof t=="function"?n.refCleanup=t(i):t.current=i}}catch(s){Un(n,e,s)}}function ut(n,e){var t=n.ref,i=n.refCleanup;if(t!==null)if(typeof i=="function")try{i()}catch(s){Un(n,e,s)}finally{n.refCleanup=null,n=n.alternate,n!=null&&(n.refCleanup=null)}else if(typeof t=="function")try{t(null)}catch(s){Un(n,e,s)}else t.current=null}function Pm(n){var e=n.type,t=n.memoizedProps,i=n.stateNode;try{n:switch(e){case"button":case"input":case"select":case"textarea":t.autoFocus&&i.focus();break n;case"img":t.src?i.src=t.src:t.srcSet&&(i.srcset=t.srcSet)}}catch(s){Un(n,n.return,s)}}function Xs(n,e,t){try{var i=n.stateNode;d_(i,n.type,t,e),i[xe]=e}catch(s){Un(n,n.return,s)}}function nd(n){return n.tag===5||n.tag===3||n.tag===26||n.tag===27&&Wt(n.type)||n.tag===4}function Hs(n){n:for(;;){for(;n.sibling===null;){if(n.return===null||nd(n.return))return null;n=n.return}for(n.sibling.return=n.return,n=n.sibling;n.tag!==5&&n.tag!==6&&n.tag!==18;){if(n.tag===27&&Wt(n.type)||n.flags&2||n.child===null||n.tag===4)continue n;n.child.return=n,n=n.child}if(!(n.flags&2))return n.stateNode}}function js(n,e,t){var i=n.tag;if(i===5||i===6)n=n.stateNode,e?(t.nodeType===9?t.body:t.nodeName==="HTML"?t.ownerDocument.body:t).insertBefore(n,e):(e=t.nodeType===9?t.body:t.nodeName==="HTML"?t.ownerDocument.body:t,e.appendChild(n),t=t._reactRootContainer,t!=null||e.onclick!==null||(e.onclick=ht));else if(i!==4&&(i===27&&Wt(n.type)&&(t=n.stateNode,e=null),n=n.child,n!==null))for(js(n,e,t),n=n.sibling;n!==null;)js(n,e,t),n=n.sibling}function Tu(n,e,t){var i=n.tag;if(i===5||i===6)n=n.stateNode,e?t.insertBefore(n,e):t.appendChild(n);else if(i!==4&&(i===27&&Wt(n.type)&&(t=n.stateNode),n=n.child,n!==null))for(Tu(n,e,t),n=n.sibling;n!==null;)Tu(n,e,t),n=n.sibling}function ed(n){var e=n.stateNode,t=n.memoizedProps;try{for(var i=n.type,s=e.attributes;s.length;)e.removeAttributeNode(s[0]);me(e,i,t),e[se]=n,e[xe]=t}catch(o){Un(n,n.return,o)}}var St=!1,te=!1,qs=!1,td=typeof WeakSet=="function"?WeakSet:Set,re=null;function Qy(n,e){if(n=n.containerInfo,co=Vu,n=hf(n),Ur(n)){if("selectionStart"in n)var t={start:n.selectionStart,end:n.selectionEnd};else n:{t=(t=n.ownerDocument)&&t.defaultView||window;var i=t.getSelection&&t.getSelection();if(i&&i.rangeCount!==0){t=i.anchorNode;var s=i.anchorOffset,o=i.focusNode;i=i.focusOffset;try{t.nodeType,o.nodeType}catch{t=null;break n}var g=0,v=-1,S=-1,N=0,G=0,V=n,M=null;e:for(;;){for(var U;V!==t||s!==0&&V.nodeType!==3||(v=g+s),V!==o||i!==0&&V.nodeType!==3||(S=g+i),V.nodeType===3&&(g+=V.nodeValue.length),(U=V.firstChild)!==null;)M=V,V=U;for(;;){if(V===n)break e;if(M===t&&++N===s&&(v=g),M===o&&++G===i&&(S=g),(U=V.nextSibling)!==null)break;V=M,M=V.parentNode}V=U}t=v===-1||S===-1?null:{start:v,end:S}}else t=null}t=t||{start:0,end:0}}else t=null;for(fo={focusedElem:n,selectionRange:t},Vu=!1,re=e;re!==null;)if(e=re,n=e.child,(e.subtreeFlags&1028)!==0&&n!==null)n.return=e,re=n;else for(;re!==null;){switch(e=re,o=e.alternate,n=e.flags,e.tag){case 0:if((n&4)!==0&&(n=e.updateQueue,n=n!==null?n.events:null,n!==null))for(t=0;t<n.length;t++)s=n[t],s.ref.impl=s.nextImpl;break;case 11:case 15:break;case 1:if((n&1024)!==0&&o!==null){n=void 0,t=e,s=o.memoizedProps,o=o.memoizedState,i=t.stateNode;try{var an=bl(t.type,s);n=i.getSnapshotBeforeUpdate(an,o),i.__reactInternalSnapshotBeforeUpdate=n}catch(hn){Un(t,t.return,hn)}}break;case 3:if((n&1024)!==0){if(n=e.stateNode.containerInfo,t=n.nodeType,t===9)po(n);else if(t===1)switch(n.nodeName){case"HEAD":case"HTML":case"BODY":po(n);break;default:n.textContent=""}}break;case 5:case 26:case 27:case 6:case 4:case 17:break;default:if((n&1024)!==0)throw Error(r(163))}if(n=e.sibling,n!==null){n.return=e.return,re=n;break}re=e.return}}function ld(n,e,t){var i=t.flags;switch(t.tag){case 0:case 11:case 15:At(n,t),i&4&&Pi(5,t);break;case 1:if(At(n,t),i&4)if(n=t.stateNode,e===null)try{n.componentDidMount()}catch(g){Un(t,t.return,g)}else{var s=bl(t.type,e.memoizedProps);e=e.memoizedState;try{n.componentDidUpdate(s,e,n.__reactInternalSnapshotBeforeUpdate)}catch(g){Un(t,t.return,g)}}i&64&&Wm(t),i&512&&na(t,t.return);break;case 3:if(At(n,t),i&64&&(n=t.updateQueue,n!==null)){if(e=null,t.child!==null)switch(t.child.tag){case 27:case 5:e=t.child.stateNode;break;case 1:e=t.child.stateNode}try{Hf(n,e)}catch(g){Un(t,t.return,g)}}break;case 27:e===null&&i&4&&ed(t);case 26:case 5:At(n,t),e===null&&i&4&&Pm(t),i&512&&na(t,t.return);break;case 12:At(n,t);break;case 31:At(n,t),i&4&&ud(n,t);break;case 13:At(n,t),i&4&&rd(n,t),i&64&&(n=t.memoizedState,n!==null&&(n=n.dehydrated,n!==null&&(t=e_.bind(null,t),E_(n,t))));break;case 22:if(i=t.memoizedState!==null||St,!i){e=e!==null&&e.memoizedState!==null||te,s=St;var o=te;St=i,(te=e)&&!o?zt(n,t,(t.subtreeFlags&8772)!==0):At(n,t),St=s,te=o}break;case 30:break;default:At(n,t)}}function id(n){var e=n.alternate;e!==null&&(n.alternate=null,id(e)),n.child=null,n.deletions=null,n.sibling=null,n.tag===5&&(e=n.stateNode,e!==null&&vr(e)),n.stateNode=null,n.return=null,n.dependencies=null,n.memoizedProps=null,n.memoizedState=null,n.pendingProps=null,n.stateNode=null,n.updateQueue=null}var Zn=null,Se=!1;function kt(n,e,t){for(t=t.child;t!==null;)ad(n,e,t),t=t.sibling}function ad(n,e,t){if(ie&&typeof ie.onCommitFiberUnmount=="function")try{ie.onCommitFiberUnmount(_e,t)}catch{}switch(t.tag){case 26:te||ut(t,e),kt(n,e,t),t.memoizedState?t.memoizedState.count--:t.stateNode&&(t=t.stateNode,t.parentNode.removeChild(t));break;case 27:te||ut(t,e);var i=Zn,s=Se;Wt(t.type)&&(Zn=t.stateNode,Se=!1),kt(n,e,t),oa(t.stateNode),Zn=i,Se=s;break;case 5:te||ut(t,e);case 6:if(i=Zn,s=Se,Zn=null,kt(n,e,t),Zn=i,Se=s,Zn!==null)if(Se)try{(Zn.nodeType===9?Zn.body:Zn.nodeName==="HTML"?Zn.ownerDocument.body:Zn).removeChild(t.stateNode)}catch(o){Un(t,e,o)}else try{Zn.removeChild(t.stateNode)}catch(o){Un(t,e,o)}break;case 18:Zn!==null&&(Se?(n=Zn,Wd(n.nodeType===9?n.body:n.nodeName==="HTML"?n.ownerDocument.body:n,t.stateNode),di(n)):Wd(Zn,t.stateNode));break;case 4:i=Zn,s=Se,Zn=t.stateNode.containerInfo,Se=!0,kt(n,e,t),Zn=i,Se=s;break;case 0:case 11:case 14:case 15:Vt(2,t,e),te||Vt(4,t,e),kt(n,e,t);break;case 1:te||(ut(t,e),i=t.stateNode,typeof i.componentWillUnmount=="function"&&$m(t,e,i)),kt(n,e,t);break;case 21:kt(n,e,t);break;case 22:te=(i=te)||t.memoizedState!==null,kt(n,e,t),te=i;break;default:kt(n,e,t)}}function ud(n,e){if(e.memoizedState===null&&(n=e.alternate,n!==null&&(n=n.memoizedState,n!==null))){n=n.dehydrated;try{di(n)}catch(t){Un(e,e.return,t)}}}function rd(n,e){if(e.memoizedState===null&&(n=e.alternate,n!==null&&(n=n.memoizedState,n!==null&&(n=n.dehydrated,n!==null))))try{di(n)}catch(t){Un(e,e.return,t)}}function Fy(n){switch(n.tag){case 31:case 13:case 19:var e=n.stateNode;return e===null&&(e=n.stateNode=new td),e;case 22:return n=n.stateNode,e=n._retryCache,e===null&&(e=n._retryCache=new td),e;default:throw Error(r(435,n.tag))}}function Su(n,e){var t=Fy(n);e.forEach(function(i){if(!t.has(i)){t.add(i);var s=t_.bind(null,n,i);i.then(s,s)}})}function ke(n,e){var t=e.deletions;if(t!==null)for(var i=0;i<t.length;i++){var s=t[i],o=n,g=e,v=g;n:for(;v!==null;){switch(v.tag){case 27:if(Wt(v.type)){Zn=v.stateNode,Se=!1;break n}break;case 5:Zn=v.stateNode,Se=!1;break n;case 3:case 4:Zn=v.stateNode.containerInfo,Se=!0;break n}v=v.return}if(Zn===null)throw Error(r(160));ad(o,g,s),Zn=null,Se=!1,o=s.alternate,o!==null&&(o.return=null),s.return=null}if(e.subtreeFlags&13886)for(e=e.child;e!==null;)sd(e,n),e=e.sibling}var et=null;function sd(n,e){var t=n.alternate,i=n.flags;switch(n.tag){case 0:case 11:case 14:case 15:ke(e,n),Ae(n),i&4&&(Vt(3,n,n.return),Pi(3,n),Vt(5,n,n.return));break;case 1:ke(e,n),Ae(n),i&512&&(te||t===null||ut(t,t.return)),i&64&&St&&(n=n.updateQueue,n!==null&&(i=n.callbacks,i!==null&&(t=n.shared.hiddenCallbacks,n.shared.hiddenCallbacks=t===null?i:t.concat(i))));break;case 26:var s=et;if(ke(e,n),Ae(n),i&512&&(te||t===null||ut(t,t.return)),i&4){var o=t!==null?t.memoizedState:null;if(i=n.memoizedState,t===null)if(i===null)if(n.stateNode===null){n:{i=n.type,t=n.memoizedProps,s=s.ownerDocument||s;e:switch(i){case"title":o=s.getElementsByTagName("title")[0],(!o||o[zi]||o[se]||o.namespaceURI==="http://www.w3.org/2000/svg"||o.hasAttribute("itemprop"))&&(o=s.createElement(i),s.head.insertBefore(o,s.querySelector("head > title"))),me(o,i,t),o[se]=n,ue(o),i=o;break n;case"link":var g=sh("link","href",s).get(i+(t.href||""));if(g){for(var v=0;v<g.length;v++)if(o=g[v],o.getAttribute("href")===(t.href==null||t.href===""?null:t.href)&&o.getAttribute("rel")===(t.rel==null?null:t.rel)&&o.getAttribute("title")===(t.title==null?null:t.title)&&o.getAttribute("crossorigin")===(t.crossOrigin==null?null:t.crossOrigin)){g.splice(v,1);break e}}o=s.createElement(i),me(o,i,t),s.head.appendChild(o);break;case"meta":if(g=sh("meta","content",s).get(i+(t.content||""))){for(v=0;v<g.length;v++)if(o=g[v],o.getAttribute("content")===(t.content==null?null:""+t.content)&&o.getAttribute("name")===(t.name==null?null:t.name)&&o.getAttribute("property")===(t.property==null?null:t.property)&&o.getAttribute("http-equiv")===(t.httpEquiv==null?null:t.httpEquiv)&&o.getAttribute("charset")===(t.charSet==null?null:t.charSet)){g.splice(v,1);break e}}o=s.createElement(i),me(o,i,t),s.head.appendChild(o);break;default:throw Error(r(468,i))}o[se]=n,ue(o),i=o}n.stateNode=i}else oh(s,n.type,n.stateNode);else n.stateNode=rh(s,i,n.memoizedProps);else o!==i?(o===null?t.stateNode!==null&&(t=t.stateNode,t.parentNode.removeChild(t)):o.count--,i===null?oh(s,n.type,n.stateNode):rh(s,i,n.memoizedProps)):i===null&&n.stateNode!==null&&Xs(n,n.memoizedProps,t.memoizedProps)}break;case 27:ke(e,n),Ae(n),i&512&&(te||t===null||ut(t,t.return)),t!==null&&i&4&&Xs(n,n.memoizedProps,t.memoizedProps);break;case 5:if(ke(e,n),Ae(n),i&512&&(te||t===null||ut(t,t.return)),n.flags&32){s=n.stateNode;try{Ul(s,"")}catch(an){Un(n,n.return,an)}}i&4&&n.stateNode!=null&&(s=n.memoizedProps,Xs(n,s,t!==null?t.memoizedProps:s)),i&1024&&(qs=!0);break;case 6:if(ke(e,n),Ae(n),i&4){if(n.stateNode===null)throw Error(r(162));i=n.memoizedProps,t=n.stateNode;try{t.nodeValue=i}catch(an){Un(n,n.return,an)}}break;case 3:if(Xu=null,s=et,et=Gu(e.containerInfo),ke(e,n),et=s,Ae(n),i&4&&t!==null&&t.memoizedState.isDehydrated)try{di(e.containerInfo)}catch(an){Un(n,n.return,an)}qs&&(qs=!1,od(n));break;case 4:i=et,et=Gu(n.stateNode.containerInfo),ke(e,n),Ae(n),et=i;break;case 12:ke(e,n),Ae(n);break;case 31:ke(e,n),Ae(n),i&4&&(i=n.updateQueue,i!==null&&(n.updateQueue=null,Su(n,i)));break;case 13:ke(e,n),Ae(n),n.child.flags&8192&&n.memoizedState!==null!=(t!==null&&t.memoizedState!==null)&&(Au=ye()),i&4&&(i=n.updateQueue,i!==null&&(n.updateQueue=null,Su(n,i)));break;case 22:s=n.memoizedState!==null;var S=t!==null&&t.memoizedState!==null,N=St,G=te;if(St=N||s,te=G||S,ke(e,n),te=G,St=N,Ae(n),i&8192)n:for(e=n.stateNode,e._visibility=s?e._visibility&-2:e._visibility|1,s&&(t===null||S||St||te||El(n)),t=null,e=n;;){if(e.tag===5||e.tag===26){if(t===null){S=t=e;try{if(o=S.stateNode,s)g=o.style,typeof g.setProperty=="function"?g.setProperty("display","none","important"):g.display="none";else{v=S.stateNode;var V=S.memoizedProps.style,M=V!=null&&V.hasOwnProperty("display")?V.display:null;v.style.display=M==null||typeof M=="boolean"?"":(""+M).trim()}}catch(an){Un(S,S.return,an)}}}else if(e.tag===6){if(t===null){S=e;try{S.stateNode.nodeValue=s?"":S.memoizedProps}catch(an){Un(S,S.return,an)}}}else if(e.tag===18){if(t===null){S=e;try{var U=S.stateNode;s?$d(U,!0):$d(S.stateNode,!1)}catch(an){Un(S,S.return,an)}}}else if((e.tag!==22&&e.tag!==23||e.memoizedState===null||e===n)&&e.child!==null){e.child.return=e,e=e.child;continue}if(e===n)break n;for(;e.sibling===null;){if(e.return===null||e.return===n)break n;t===e&&(t=null),e=e.return}t===e&&(t=null),e.sibling.return=e.return,e=e.sibling}i&4&&(i=n.updateQueue,i!==null&&(t=i.retryQueue,t!==null&&(i.retryQueue=null,Su(n,t))));break;case 19:ke(e,n),Ae(n),i&4&&(i=n.updateQueue,i!==null&&(n.updateQueue=null,Su(n,i)));break;case 30:break;case 21:break;default:ke(e,n),Ae(n)}}function Ae(n){var e=n.flags;if(e&2){try{for(var t,i=n.return;i!==null;){if(nd(i)){t=i;break}i=i.return}if(t==null)throw Error(r(160));switch(t.tag){case 27:var s=t.stateNode,o=Hs(n);Tu(n,o,s);break;case 5:var g=t.stateNode;t.flags&32&&(Ul(g,""),t.flags&=-33);var v=Hs(n);Tu(n,v,g);break;case 3:case 4:var S=t.stateNode.containerInfo,N=Hs(n);js(n,N,S);break;default:throw Error(r(161))}}catch(G){Un(n,n.return,G)}n.flags&=-3}e&4096&&(n.flags&=-4097)}function od(n){if(n.subtreeFlags&1024)for(n=n.child;n!==null;){var e=n;od(e),e.tag===5&&e.flags&1024&&e.stateNode.reset(),n=n.sibling}}function At(n,e){if(e.subtreeFlags&8772)for(e=e.child;e!==null;)ld(n,e.alternate,e),e=e.sibling}function El(n){for(n=n.child;n!==null;){var e=n;switch(e.tag){case 0:case 11:case 14:case 15:Vt(4,e,e.return),El(e);break;case 1:ut(e,e.return);var t=e.stateNode;typeof t.componentWillUnmount=="function"&&$m(e,e.return,t),El(e);break;case 27:oa(e.stateNode);case 26:case 5:ut(e,e.return),El(e);break;case 22:e.memoizedState===null&&El(e);break;case 30:El(e);break;default:El(e)}n=n.sibling}}function zt(n,e,t){for(t=t&&(e.subtreeFlags&8772)!==0,e=e.child;e!==null;){var i=e.alternate,s=n,o=e,g=o.flags;switch(o.tag){case 0:case 11:case 15:zt(s,o,t),Pi(4,o);break;case 1:if(zt(s,o,t),i=o,s=i.stateNode,typeof s.componentDidMount=="function")try{s.componentDidMount()}catch(N){Un(i,i.return,N)}if(i=o,s=i.updateQueue,s!==null){var v=i.stateNode;try{var S=s.shared.hiddenCallbacks;if(S!==null)for(s.shared.hiddenCallbacks=null,s=0;s<S.length;s++)Xf(S[s],v)}catch(N){Un(i,i.return,N)}}t&&g&64&&Wm(o),na(o,o.return);break;case 27:ed(o);case 26:case 5:zt(s,o,t),t&&i===null&&g&4&&Pm(o),na(o,o.return);break;case 12:zt(s,o,t);break;case 31:zt(s,o,t),t&&g&4&&ud(s,o);break;case 13:zt(s,o,t),t&&g&4&&rd(s,o);break;case 22:o.memoizedState===null&&zt(s,o,t),na(o,o.return);break;case 30:break;default:zt(s,o,t)}e=e.sibling}}function Vs(n,e){var t=null;n!==null&&n.memoizedState!==null&&n.memoizedState.cachePool!==null&&(t=n.memoizedState.cachePool.pool),n=null,e.memoizedState!==null&&e.memoizedState.cachePool!==null&&(n=e.memoizedState.cachePool.pool),n!==t&&(n!=null&&n.refCount++,t!=null&&Xi(t))}function Ys(n,e){n=null,e.alternate!==null&&(n=e.alternate.memoizedState.cache),e=e.memoizedState.cache,e!==n&&(e.refCount++,n!=null&&Xi(n))}function tt(n,e,t,i){if(e.subtreeFlags&10256)for(e=e.child;e!==null;)cd(n,e,t,i),e=e.sibling}function cd(n,e,t,i){var s=e.flags;switch(e.tag){case 0:case 11:case 15:tt(n,e,t,i),s&2048&&Pi(9,e);break;case 1:tt(n,e,t,i);break;case 3:tt(n,e,t,i),s&2048&&(n=null,e.alternate!==null&&(n=e.alternate.memoizedState.cache),e=e.memoizedState.cache,e!==n&&(e.refCount++,n!=null&&Xi(n)));break;case 12:if(s&2048){tt(n,e,t,i),n=e.stateNode;try{var o=e.memoizedProps,g=o.id,v=o.onPostCommit;typeof v=="function"&&v(g,e.alternate===null?"mount":"update",n.passiveEffectDuration,-0)}catch(S){Un(e,e.return,S)}}else tt(n,e,t,i);break;case 31:tt(n,e,t,i);break;case 13:tt(n,e,t,i);break;case 23:break;case 22:o=e.stateNode,g=e.alternate,e.memoizedState!==null?o._visibility&2?tt(n,e,t,i):ea(n,e):o._visibility&2?tt(n,e,t,i):(o._visibility|=2,ti(n,e,t,i,(e.subtreeFlags&10256)!==0||!1)),s&2048&&Vs(g,e);break;case 24:tt(n,e,t,i),s&2048&&Ys(e.alternate,e);break;default:tt(n,e,t,i)}}function ti(n,e,t,i,s){for(s=s&&((e.subtreeFlags&10256)!==0||!1),e=e.child;e!==null;){var o=n,g=e,v=t,S=i,N=g.flags;switch(g.tag){case 0:case 11:case 15:ti(o,g,v,S,s),Pi(8,g);break;case 23:break;case 22:var G=g.stateNode;g.memoizedState!==null?G._visibility&2?ti(o,g,v,S,s):ea(o,g):(G._visibility|=2,ti(o,g,v,S,s)),s&&N&2048&&Vs(g.alternate,g);break;case 24:ti(o,g,v,S,s),s&&N&2048&&Ys(g.alternate,g);break;default:ti(o,g,v,S,s)}e=e.sibling}}function ea(n,e){if(e.subtreeFlags&10256)for(e=e.child;e!==null;){var t=n,i=e,s=i.flags;switch(i.tag){case 22:ea(t,i),s&2048&&Vs(i.alternate,i);break;case 24:ea(t,i),s&2048&&Ys(i.alternate,i);break;default:ea(t,i)}e=e.sibling}}var ta=8192;function li(n,e,t){if(n.subtreeFlags&ta)for(n=n.child;n!==null;)fd(n,e,t),n=n.sibling}function fd(n,e,t){switch(n.tag){case 26:li(n,e,t),n.flags&ta&&n.memoizedState!==null&&O_(t,et,n.memoizedState,n.memoizedProps);break;case 5:li(n,e,t);break;case 3:case 4:var i=et;et=Gu(n.stateNode.containerInfo),li(n,e,t),et=i;break;case 22:n.memoizedState===null&&(i=n.alternate,i!==null&&i.memoizedState!==null?(i=ta,ta=16777216,li(n,e,t),ta=i):li(n,e,t));break;default:li(n,e,t)}}function md(n){var e=n.alternate;if(e!==null&&(n=e.child,n!==null)){e.child=null;do e=n.sibling,n.sibling=null,n=e;while(n!==null)}}function la(n){var e=n.deletions;if((n.flags&16)!==0){if(e!==null)for(var t=0;t<e.length;t++){var i=e[t];re=i,hd(i,n)}md(n)}if(n.subtreeFlags&10256)for(n=n.child;n!==null;)dd(n),n=n.sibling}function dd(n){switch(n.tag){case 0:case 11:case 15:la(n),n.flags&2048&&Vt(9,n,n.return);break;case 3:la(n);break;case 12:la(n);break;case 22:var e=n.stateNode;n.memoizedState!==null&&e._visibility&2&&(n.return===null||n.return.tag!==13)?(e._visibility&=-3,ku(n)):la(n);break;default:la(n)}}function ku(n){var e=n.deletions;if((n.flags&16)!==0){if(e!==null)for(var t=0;t<e.length;t++){var i=e[t];re=i,hd(i,n)}md(n)}for(n=n.child;n!==null;){switch(e=n,e.tag){case 0:case 11:case 15:Vt(8,e,e.return),ku(e);break;case 22:t=e.stateNode,t._visibility&2&&(t._visibility&=-3,ku(e));break;default:ku(e)}n=n.sibling}}function hd(n,e){for(;re!==null;){var t=re;switch(t.tag){case 0:case 11:case 15:Vt(8,t,e);break;case 23:case 22:if(t.memoizedState!==null&&t.memoizedState.cachePool!==null){var i=t.memoizedState.cachePool.pool;i!=null&&i.refCount++}break;case 24:Xi(t.memoizedState.cache)}if(i=t.child,i!==null)i.return=t,re=i;else n:for(t=n;re!==null;){i=re;var s=i.sibling,o=i.return;if(id(i),i===t){re=null;break n}if(s!==null){s.return=o,re=s;break n}re=o}}}var Zy={getCacheForType:function(n){var e=ce(Pn),t=e.data.get(n);return t===void 0&&(t=n(),e.data.set(n,t)),t},cacheSignal:function(){return ce(Pn).controller.signal}},Ky=typeof WeakMap=="function"?WeakMap:Map,On=0,jn=null,Tn=null,zn=0,Ln=0,Ue=null,Yt=!1,ii=!1,Qs=!1,Rt=0,Jn=0,Qt=0,xl=0,Fs=0,Be=0,ai=0,ia=null,ze=null,Zs=!1,Au=0,pd=0,zu=1/0,Ru=null,Ft=null,ae=0,Zt=null,ui=null,wt=0,Ks=0,Js=null,gd=null,aa=0,Ws=null;function Ge(){return(On&2)!==0&&zn!==0?zn&-zn:L.T!==null?lo():Nc()}function yd(){if(Be===0)if((zn&536870912)===0||wn){var n=Ua;Ua<<=1,(Ua&3932160)===0&&(Ua=262144),Be=n}else Be=536870912;return n=Me.current,n!==null&&(n.flags|=32),Be}function Re(n,e,t){(n===jn&&(Ln===2||Ln===9)||n.cancelPendingCommit!==null)&&(ri(n,0),Kt(n,zn,Be,!1)),Ai(n,t),((On&2)===0||n!==jn)&&(n===jn&&((On&2)===0&&(xl|=t),Jn===4&&Kt(n,zn,Be,!1)),rt(n))}function _d(n,e,t){if((On&6)!==0)throw Error(r(327));var i=!t&&(e&127)===0&&(e&n.expiredLanes)===0||ki(n,e),s=i?$y(n,e):Ps(n,e,!0),o=i;do{if(s===0){ii&&!i&&Kt(n,e,0,!1);break}else{if(t=n.current.alternate,o&&!Jy(t)){s=Ps(n,e,!1),o=!1;continue}if(s===2){if(o=e,n.errorRecoveryDisabledLanes&o)var g=0;else g=n.pendingLanes&-536870913,g=g!==0?g:g&536870912?536870912:0;if(g!==0){e=g;n:{var v=n;s=ia;var S=v.current.memoizedState.isDehydrated;if(S&&(ri(v,g).flags|=256),g=Ps(v,g,!1),g!==2){if(Qs&&!S){v.errorRecoveryDisabledLanes|=o,xl|=o,s=4;break n}o=ze,ze=s,o!==null&&(ze===null?ze=o:ze.push.apply(ze,o))}s=g}if(o=!1,s!==2)continue}}if(s===1){ri(n,0),Kt(n,e,0,!0);break}n:{switch(i=n,o=s,o){case 0:case 1:throw Error(r(345));case 4:if((e&4194048)!==e)break;case 6:Kt(i,e,Be,!Yt);break n;case 2:ze=null;break;case 3:case 5:break;default:throw Error(r(329))}if((e&62914560)===e&&(s=Au+300-ye(),10<s)){if(Kt(i,e,Be,!Yt),Ga(i,0,!0)!==0)break n;wt=e,i.timeoutHandle=Kd(vd.bind(null,i,t,ze,Ru,Zs,e,Be,xl,ai,Yt,o,"Throttled",-0,0),s);break n}vd(i,t,ze,Ru,Zs,e,Be,xl,ai,Yt,o,null,-0,0)}}break}while(!0);rt(n)}function vd(n,e,t,i,s,o,g,v,S,N,G,V,M,U){if(n.timeoutHandle=-1,V=e.subtreeFlags,V&8192||(V&16785408)===16785408){V={stylesheets:null,count:0,imgCount:0,imgBytes:0,suspenseyImages:[],waitingForImages:!0,waitingForViewTransition:!1,unsuspend:ht},fd(e,o,V);var an=(o&62914560)===o?Au-ye():(o&4194048)===o?pd-ye():0;if(an=M_(V,an),an!==null){wt=o,n.cancelPendingCommit=an(zd.bind(null,n,e,o,t,i,s,g,v,S,G,V,null,M,U)),Kt(n,o,g,!N);return}}zd(n,e,o,t,i,s,g,v,S)}function Jy(n){for(var e=n;;){var t=e.tag;if((t===0||t===11||t===15)&&e.flags&16384&&(t=e.updateQueue,t!==null&&(t=t.stores,t!==null)))for(var i=0;i<t.length;i++){var s=t[i],o=s.getSnapshot;s=s.value;try{if(!De(o(),s))return!1}catch{return!1}}if(t=e.child,e.subtreeFlags&16384&&t!==null)t.return=e,e=t;else{if(e===n)break;for(;e.sibling===null;){if(e.return===null||e.return===n)return!0;e=e.return}e.sibling.return=e.return,e=e.sibling}}return!0}function Kt(n,e,t,i){e&=~Fs,e&=~xl,n.suspendedLanes|=e,n.pingedLanes&=~e,i&&(n.warmLanes|=e),i=n.expirationTimes;for(var s=e;0<s;){var o=31-Hn(s),g=1<<o;i[o]=-1,s&=~g}t!==0&&Rc(n,t,e)}function wu(){return(On&6)===0?(ua(0),!1):!0}function $s(){if(Tn!==null){if(Ln===0)var n=Tn.return;else n=Tn,_t=dl=null,hs(n),Wl=null,ji=0,n=Tn;for(;n!==null;)Jm(n.alternate,n),n=n.return;Tn=null}}function ri(n,e){var t=n.timeoutHandle;t!==-1&&(n.timeoutHandle=-1,g_(t)),t=n.cancelPendingCommit,t!==null&&(n.cancelPendingCommit=null,t()),wt=0,$s(),jn=n,Tn=t=gt(n.current,null),zn=e,Ln=0,Ue=null,Yt=!1,ii=ki(n,e),Qs=!1,ai=Be=Fs=xl=Qt=Jn=0,ze=ia=null,Zs=!1,(e&8)!==0&&(e|=e&32);var i=n.entangledLanes;if(i!==0)for(n=n.entanglements,i&=e;0<i;){var s=31-Hn(i),o=1<<s;e|=n[s],i&=~o}return Rt=e,Ja(),t}function bd(n,e){_n=null,L.H=Ji,e===Jl||e===iu?(e=Uf(),Ln=3):e===ts?(e=Uf(),Ln=4):Ln=e===Cs?8:e!==null&&typeof e=="object"&&typeof e.then=="function"?6:1,Ue=e,Tn===null&&(Jn=1,_u(n,Ye(e,n.current)))}function Ed(){var n=Me.current;return n===null?!0:(zn&4194048)===zn?Ke===null:(zn&62914560)===zn||(zn&536870912)!==0?n===Ke:!1}function xd(){var n=L.H;return L.H=Ji,n===null?Ji:n}function Td(){var n=L.A;return L.A=Zy,n}function Cu(){Jn=4,Yt||(zn&4194048)!==zn&&Me.current!==null||(ii=!0),(Qt&134217727)===0&&(xl&134217727)===0||jn===null||Kt(jn,zn,Be,!1)}function Ps(n,e,t){var i=On;On|=2;var s=xd(),o=Td();(jn!==n||zn!==e)&&(Ru=null,ri(n,e)),e=!1;var g=Jn;n:do try{if(Ln!==0&&Tn!==null){var v=Tn,S=Ue;switch(Ln){case 8:$s(),g=6;break n;case 3:case 2:case 9:case 6:Me.current===null&&(e=!0);var N=Ln;if(Ln=0,Ue=null,si(n,v,S,N),t&&ii){g=0;break n}break;default:N=Ln,Ln=0,Ue=null,si(n,v,S,N)}}Wy(),g=Jn;break}catch(G){bd(n,G)}while(!0);return e&&n.shellSuspendCounter++,_t=dl=null,On=i,L.H=s,L.A=o,Tn===null&&(jn=null,zn=0,Ja()),g}function Wy(){for(;Tn!==null;)Sd(Tn)}function $y(n,e){var t=On;On|=2;var i=xd(),s=Td();jn!==n||zn!==e?(Ru=null,zu=ye()+500,ri(n,e)):ii=ki(n,e);n:do try{if(Ln!==0&&Tn!==null){e=Tn;var o=Ue;e:switch(Ln){case 1:Ln=0,Ue=null,si(n,e,o,1);break;case 2:case 9:if(Mf(o)){Ln=0,Ue=null,kd(e);break}e=function(){Ln!==2&&Ln!==9||jn!==n||(Ln=7),rt(n)},o.then(e,e);break n;case 3:Ln=7;break n;case 4:Ln=5;break n;case 7:Mf(o)?(Ln=0,Ue=null,kd(e)):(Ln=0,Ue=null,si(n,e,o,7));break;case 5:var g=null;switch(Tn.tag){case 26:g=Tn.memoizedState;case 5:case 27:var v=Tn;if(g?ch(g):v.stateNode.complete){Ln=0,Ue=null;var S=v.sibling;if(S!==null)Tn=S;else{var N=v.return;N!==null?(Tn=N,Nu(N)):Tn=null}break e}}Ln=0,Ue=null,si(n,e,o,5);break;case 6:Ln=0,Ue=null,si(n,e,o,6);break;case 8:$s(),Jn=6;break n;default:throw Error(r(462))}}Py();break}catch(G){bd(n,G)}while(!0);return _t=dl=null,L.H=i,L.A=s,On=t,Tn!==null?0:(jn=null,zn=0,Ja(),Jn)}function Py(){for(;Tn!==null&&!mr();)Sd(Tn)}function Sd(n){var e=Zm(n.alternate,n,Rt);n.memoizedProps=n.pendingProps,e===null?Nu(n):Tn=e}function kd(n){var e=n,t=e.alternate;switch(e.tag){case 15:case 0:e=jm(t,e,e.pendingProps,e.type,void 0,zn);break;case 11:e=jm(t,e,e.pendingProps,e.type.render,e.ref,zn);break;case 5:hs(e);default:Jm(t,e),e=Tn=Tf(e,Rt),e=Zm(t,e,Rt)}n.memoizedProps=n.pendingProps,e===null?Nu(n):Tn=e}function si(n,e,t,i){_t=dl=null,hs(e),Wl=null,ji=0;var s=e.return;try{if(Hy(n,s,e,t,zn)){Jn=1,_u(n,Ye(t,n.current)),Tn=null;return}}catch(o){if(s!==null)throw Tn=s,o;Jn=1,_u(n,Ye(t,n.current)),Tn=null;return}e.flags&32768?(wn||i===1?n=!0:ii||(zn&536870912)!==0?n=!1:(Yt=n=!0,(i===2||i===9||i===3||i===6)&&(i=Me.current,i!==null&&i.tag===13&&(i.flags|=16384))),Ad(e,n)):Nu(e)}function Nu(n){var e=n;do{if((e.flags&32768)!==0){Ad(e,Yt);return}n=e.return;var t=Vy(e.alternate,e,Rt);if(t!==null){Tn=t;return}if(e=e.sibling,e!==null){Tn=e;return}Tn=e=n}while(e!==null);Jn===0&&(Jn=5)}function Ad(n,e){do{var t=Yy(n.alternate,n);if(t!==null){t.flags&=32767,Tn=t;return}if(t=n.return,t!==null&&(t.flags|=32768,t.subtreeFlags=0,t.deletions=null),!e&&(n=n.sibling,n!==null)){Tn=n;return}Tn=n=t}while(n!==null);Jn=6,Tn=null}function zd(n,e,t,i,s,o,g,v,S){n.cancelPendingCommit=null;do Du();while(ae!==0);if((On&6)!==0)throw Error(r(327));if(e!==null){if(e===n.current)throw Error(r(177));if(o=e.lanes|e.childLanes,o|=Hr,Dg(n,t,o,g,v,S),n===jn&&(Tn=jn=null,zn=0),ui=e,Zt=n,wt=t,Ks=o,Js=s,gd=i,(e.subtreeFlags&10256)!==0||(e.flags&10256)!==0?(n.callbackNode=null,n.callbackPriority=0,l_(gn,function(){return Dd(),null})):(n.callbackNode=null,n.callbackPriority=0),i=(e.flags&13878)!==0,(e.subtreeFlags&13878)!==0||i){i=L.T,L.T=null,s=Q.p,Q.p=2,g=On,On|=4;try{Qy(n,e,t)}finally{On=g,Q.p=s,L.T=i}}ae=1,Rd(),wd(),Cd()}}function Rd(){if(ae===1){ae=0;var n=Zt,e=ui,t=(e.flags&13878)!==0;if((e.subtreeFlags&13878)!==0||t){t=L.T,L.T=null;var i=Q.p;Q.p=2;var s=On;On|=4;try{sd(e,n);var o=fo,g=hf(n.containerInfo),v=o.focusedElem,S=o.selectionRange;if(g!==v&&v&&v.ownerDocument&&df(v.ownerDocument.documentElement,v)){if(S!==null&&Ur(v)){var N=S.start,G=S.end;if(G===void 0&&(G=N),"selectionStart"in v)v.selectionStart=N,v.selectionEnd=Math.min(G,v.value.length);else{var V=v.ownerDocument||document,M=V&&V.defaultView||window;if(M.getSelection){var U=M.getSelection(),an=v.textContent.length,hn=Math.min(S.start,an),Xn=S.end===void 0?hn:Math.min(S.end,an);!U.extend&&hn>Xn&&(g=Xn,Xn=hn,hn=g);var R=mf(v,hn),A=mf(v,Xn);if(R&&A&&(U.rangeCount!==1||U.anchorNode!==R.node||U.anchorOffset!==R.offset||U.focusNode!==A.node||U.focusOffset!==A.offset)){var C=V.createRange();C.setStart(R.node,R.offset),U.removeAllRanges(),hn>Xn?(U.addRange(C),U.extend(A.node,A.offset)):(C.setEnd(A.node,A.offset),U.addRange(C))}}}}for(V=[],U=v;U=U.parentNode;)U.nodeType===1&&V.push({element:U,left:U.scrollLeft,top:U.scrollTop});for(typeof v.focus=="function"&&v.focus(),v=0;v<V.length;v++){var j=V[v];j.element.scrollLeft=j.left,j.element.scrollTop=j.top}}Vu=!!co,fo=co=null}finally{On=s,Q.p=i,L.T=t}}n.current=e,ae=2}}function wd(){if(ae===2){ae=0;var n=Zt,e=ui,t=(e.flags&8772)!==0;if((e.subtreeFlags&8772)!==0||t){t=L.T,L.T=null;var i=Q.p;Q.p=2;var s=On;On|=4;try{ld(n,e.alternate,e)}finally{On=s,Q.p=i,L.T=t}}ae=3}}function Cd(){if(ae===4||ae===3){ae=0,dr();var n=Zt,e=ui,t=wt,i=gd;(e.subtreeFlags&10256)!==0||(e.flags&10256)!==0?ae=5:(ae=0,ui=Zt=null,Nd(n,n.pendingLanes));var s=n.pendingLanes;if(s===0&&(Ft=null),yr(t),e=e.stateNode,ie&&typeof ie.onCommitFiberRoot=="function")try{ie.onCommitFiberRoot(_e,e,void 0,(e.current.flags&128)===128)}catch{}if(i!==null){e=L.T,s=Q.p,Q.p=2,L.T=null;try{for(var o=n.onRecoverableError,g=0;g<i.length;g++){var v=i[g];o(v.value,{componentStack:v.stack})}}finally{L.T=e,Q.p=s}}(wt&3)!==0&&Du(),rt(n),s=n.pendingLanes,(t&261930)!==0&&(s&42)!==0?n===Ws?aa++:(aa=0,Ws=n):aa=0,ua(0)}}function Nd(n,e){(n.pooledCacheLanes&=e)===0&&(e=n.pooledCache,e!=null&&(n.pooledCache=null,Xi(e)))}function Du(){return Rd(),wd(),Cd(),Dd()}function Dd(){if(ae!==5)return!1;var n=Zt,e=Ks;Ks=0;var t=yr(wt),i=L.T,s=Q.p;try{Q.p=32>t?32:t,L.T=null,t=Js,Js=null;var o=Zt,g=wt;if(ae=0,ui=Zt=null,wt=0,(On&6)!==0)throw Error(r(331));var v=On;if(On|=4,dd(o.current),cd(o,o.current,g,t),On=v,ua(0,!1),ie&&typeof ie.onPostCommitFiberRoot=="function")try{ie.onPostCommitFiberRoot(_e,o)}catch{}return!0}finally{Q.p=s,L.T=i,Nd(n,e)}}function Od(n,e,t){e=Ye(t,e),e=ws(n.stateNode,e,2),n=Ht(n,e,2),n!==null&&(Ai(n,2),rt(n))}function Un(n,e,t){if(n.tag===3)Od(n,n,t);else for(;e!==null;){if(e.tag===3){Od(e,n,t);break}else if(e.tag===1){var i=e.stateNode;if(typeof e.type.getDerivedStateFromError=="function"||typeof i.componentDidCatch=="function"&&(Ft===null||!Ft.has(i))){n=Ye(t,n),t=Mm(2),i=Ht(e,t,2),i!==null&&(Lm(t,i,e,n),Ai(i,2),rt(i));break}}e=e.return}}function no(n,e,t){var i=n.pingCache;if(i===null){i=n.pingCache=new Ky;var s=new Set;i.set(e,s)}else s=i.get(e),s===void 0&&(s=new Set,i.set(e,s));s.has(t)||(Qs=!0,s.add(t),n=n_.bind(null,n,e,t),e.then(n,n))}function n_(n,e,t){var i=n.pingCache;i!==null&&i.delete(e),n.pingedLanes|=n.suspendedLanes&t,n.warmLanes&=~t,jn===n&&(zn&t)===t&&(Jn===4||Jn===3&&(zn&62914560)===zn&&300>ye()-Au?(On&2)===0&&ri(n,0):Fs|=t,ai===zn&&(ai=0)),rt(n)}function Md(n,e){e===0&&(e=zc()),n=cl(n,e),n!==null&&(Ai(n,e),rt(n))}function e_(n){var e=n.memoizedState,t=0;e!==null&&(t=e.retryLane),Md(n,t)}function t_(n,e){var t=0;switch(n.tag){case 31:case 13:var i=n.stateNode,s=n.memoizedState;s!==null&&(t=s.retryLane);break;case 19:i=n.stateNode;break;case 22:i=n.stateNode._retryCache;break;default:throw Error(r(314))}i!==null&&i.delete(e),Md(n,t)}function l_(n,e){return wl(n,e)}var Ou=null,oi=null,eo=!1,Mu=!1,to=!1,Jt=0;function rt(n){n!==oi&&n.next===null&&(oi===null?Ou=oi=n:oi=oi.next=n),Mu=!0,eo||(eo=!0,a_())}function ua(n,e){if(!to&&Mu){to=!0;do for(var t=!1,i=Ou;i!==null;){if(n!==0){var s=i.pendingLanes;if(s===0)var o=0;else{var g=i.suspendedLanes,v=i.pingedLanes;o=(1<<31-Hn(42|n)+1)-1,o&=s&~(g&~v),o=o&201326741?o&201326741|1:o?o|2:0}o!==0&&(t=!0,Gd(i,o))}else o=zn,o=Ga(i,i===jn?o:0,i.cancelPendingCommit!==null||i.timeoutHandle!==-1),(o&3)===0||ki(i,o)||(t=!0,Gd(i,o));i=i.next}while(t);to=!1}}function i_(){Ld()}function Ld(){Mu=eo=!1;var n=0;Jt!==0&&p_()&&(n=Jt);for(var e=ye(),t=null,i=Ou;i!==null;){var s=i.next,o=Ud(i,e);o===0?(i.next=null,t===null?Ou=s:t.next=s,s===null&&(oi=t)):(t=i,(n!==0||(o&3)!==0)&&(Mu=!0)),i=s}ae!==0&&ae!==5||ua(n),Jt!==0&&(Jt=0)}function Ud(n,e){for(var t=n.suspendedLanes,i=n.pingedLanes,s=n.expirationTimes,o=n.pendingLanes&-62914561;0<o;){var g=31-Hn(o),v=1<<g,S=s[g];S===-1?((v&t)===0||(v&i)!==0)&&(s[g]=Ng(v,e)):S<=e&&(n.expiredLanes|=v),o&=~v}if(e=jn,t=zn,t=Ga(n,n===e?t:0,n.cancelPendingCommit!==null||n.timeoutHandle!==-1),i=n.callbackNode,t===0||n===e&&(Ln===2||Ln===9)||n.cancelPendingCommit!==null)return i!==null&&i!==null&&Si(i),n.callbackNode=null,n.callbackPriority=0;if((t&3)===0||ki(n,t)){if(e=t&-t,e===n.callbackPriority)return e;switch(i!==null&&Si(i),yr(t)){case 2:case 8:t=$;break;case 32:t=gn;break;case 268435456:t=Mn;break;default:t=gn}return i=Bd.bind(null,n),t=wl(t,i),n.callbackPriority=e,n.callbackNode=t,e}return i!==null&&i!==null&&Si(i),n.callbackPriority=2,n.callbackNode=null,2}function Bd(n,e){if(ae!==0&&ae!==5)return n.callbackNode=null,n.callbackPriority=0,null;var t=n.callbackNode;if(Du()&&n.callbackNode!==t)return null;var i=zn;return i=Ga(n,n===jn?i:0,n.cancelPendingCommit!==null||n.timeoutHandle!==-1),i===0?null:(_d(n,i,e),Ud(n,ye()),n.callbackNode!=null&&n.callbackNode===t?Bd.bind(null,n):null)}function Gd(n,e){if(Du())return null;_d(n,e,!0)}function a_(){y_(function(){(On&6)!==0?wl(H,i_):Ld()})}function lo(){if(Jt===0){var n=Zl;n===0&&(n=La,La<<=1,(La&261888)===0&&(La=256)),Jt=n}return Jt}function Id(n){return n==null||typeof n=="symbol"||typeof n=="boolean"?null:typeof n=="function"?n:ja(""+n)}function Xd(n,e){var t=e.ownerDocument.createElement("input");return t.name=e.name,t.value=e.value,n.id&&t.setAttribute("form",n.id),e.parentNode.insertBefore(t,e),n=new FormData(n),t.parentNode.removeChild(t),n}function u_(n,e,t,i,s){if(e==="submit"&&t&&t.stateNode===s){var o=Id((s[xe]||null).action),g=i.submitter;g&&(e=(e=g[xe]||null)?Id(e.formAction):g.getAttribute("formAction"),e!==null&&(o=e,g=null));var v=new Qa("action","action",null,i,s);n.push({event:v,listeners:[{instance:null,listener:function(){if(i.defaultPrevented){if(Jt!==0){var S=g?Xd(s,g):new FormData(s);Ts(t,{pending:!0,data:S,method:s.method,action:o},null,S)}}else typeof o=="function"&&(v.preventDefault(),S=g?Xd(s,g):new FormData(s),Ts(t,{pending:!0,data:S,method:s.method,action:o},o,S))},currentTarget:s}]})}}for(var io=0;io<Xr.length;io++){var ao=Xr[io],r_=ao.toLowerCase(),s_=ao[0].toUpperCase()+ao.slice(1);nt(r_,"on"+s_)}nt(yf,"onAnimationEnd"),nt(_f,"onAnimationIteration"),nt(vf,"onAnimationStart"),nt("dblclick","onDoubleClick"),nt("focusin","onFocus"),nt("focusout","onBlur"),nt(Sy,"onTransitionRun"),nt(ky,"onTransitionStart"),nt(Ay,"onTransitionCancel"),nt(bf,"onTransitionEnd"),Ml("onMouseEnter",["mouseout","mouseover"]),Ml("onMouseLeave",["mouseout","mouseover"]),Ml("onPointerEnter",["pointerout","pointerover"]),Ml("onPointerLeave",["pointerout","pointerover"]),ul("onChange","change click focusin focusout input keydown keyup selectionchange".split(" ")),ul("onSelect","focusout contextmenu dragend focusin keydown keyup mousedown mouseup selectionchange".split(" ")),ul("onBeforeInput",["compositionend","keypress","textInput","paste"]),ul("onCompositionEnd","compositionend focusout keydown keypress keyup mousedown".split(" ")),ul("onCompositionStart","compositionstart focusout keydown keypress keyup mousedown".split(" ")),ul("onCompositionUpdate","compositionupdate focusout keydown keypress keyup mousedown".split(" "));var ra="abort canplay canplaythrough durationchange emptied encrypted ended error loadeddata loadedmetadata loadstart pause play playing progress ratechange resize seeked seeking stalled suspend timeupdate volumechange waiting".split(" "),o_=new Set("beforetoggle cancel close invalid load scroll scrollend toggle".split(" ").concat(ra));function Hd(n,e){e=(e&4)!==0;for(var t=0;t<n.length;t++){var i=n[t],s=i.event;i=i.listeners;n:{var o=void 0;if(e)for(var g=i.length-1;0<=g;g--){var v=i[g],S=v.instance,N=v.currentTarget;if(v=v.listener,S!==o&&s.isPropagationStopped())break n;o=v,s.currentTarget=N;try{o(s)}catch(G){Ka(G)}s.currentTarget=null,o=S}else for(g=0;g<i.length;g++){if(v=i[g],S=v.instance,N=v.currentTarget,v=v.listener,S!==o&&s.isPropagationStopped())break n;o=v,s.currentTarget=N;try{o(s)}catch(G){Ka(G)}s.currentTarget=null,o=S}}}}function Sn(n,e){var t=e[_r];t===void 0&&(t=e[_r]=new Set);var i=n+"__bubble";t.has(i)||(jd(e,n,2,!1),t.add(i))}function uo(n,e,t){var i=0;e&&(i|=4),jd(t,n,i,e)}var Lu="_reactListening"+Math.random().toString(36).slice(2);function ro(n){if(!n[Lu]){n[Lu]=!0,Mc.forEach(function(t){t!=="selectionchange"&&(o_.has(t)||uo(t,!1,n),uo(t,!0,n))});var e=n.nodeType===9?n:n.ownerDocument;e===null||e[Lu]||(e[Lu]=!0,uo("selectionchange",!1,e))}}function jd(n,e,t,i){switch(yh(e)){case 2:var s=B_;break;case 8:s=G_;break;default:s=To}t=s.bind(null,e,t,n),s=void 0,!zr||e!=="touchstart"&&e!=="touchmove"&&e!=="wheel"||(s=!0),i?s!==void 0?n.addEventListener(e,t,{capture:!0,passive:s}):n.addEventListener(e,t,!0):s!==void 0?n.addEventListener(e,t,{passive:s}):n.addEventListener(e,t,!1)}function so(n,e,t,i,s){var o=i;if((e&1)===0&&(e&2)===0&&i!==null)n:for(;;){if(i===null)return;var g=i.tag;if(g===3||g===4){var v=i.stateNode.containerInfo;if(v===s)break;if(g===4)for(g=i.return;g!==null;){var S=g.tag;if((S===3||S===4)&&g.stateNode.containerInfo===s)return;g=g.return}for(;v!==null;){if(g=Nl(v),g===null)return;if(S=g.tag,S===5||S===6||S===26||S===27){i=o=g;continue n}v=v.parentNode}}i=i.return}Qc(function(){var N=o,G=kr(t),V=[];n:{var M=Ef.get(n);if(M!==void 0){var U=Qa,an=n;switch(n){case"keypress":if(Va(t)===0)break n;case"keydown":case"keyup":U=ty;break;case"focusin":an="focus",U=Nr;break;case"focusout":an="blur",U=Nr;break;case"beforeblur":case"afterblur":U=Nr;break;case"click":if(t.button===2)break n;case"auxclick":case"dblclick":case"mousedown":case"mousemove":case"mouseup":case"mouseout":case"mouseover":case"contextmenu":U=Kc;break;case"drag":case"dragend":case"dragenter":case"dragexit":case"dragleave":case"dragover":case"dragstart":case"drop":U=Vg;break;case"touchcancel":case"touchend":case"touchmove":case"touchstart":U=ay;break;case yf:case _f:case vf:U=Fg;break;case bf:U=ry;break;case"scroll":case"scrollend":U=jg;break;case"wheel":U=oy;break;case"copy":case"cut":case"paste":U=Kg;break;case"gotpointercapture":case"lostpointercapture":case"pointercancel":case"pointerdown":case"pointermove":case"pointerout":case"pointerover":case"pointerup":U=Wc;break;case"toggle":case"beforetoggle":U=fy}var hn=(e&4)!==0,Xn=!hn&&(n==="scroll"||n==="scrollend"),R=hn?M!==null?M+"Capture":null:M;hn=[];for(var A=N,C;A!==null;){var j=A;if(C=j.stateNode,j=j.tag,j!==5&&j!==26&&j!==27||C===null||R===null||(j=wi(A,R),j!=null&&hn.push(sa(A,j,C))),Xn)break;A=A.return}0<hn.length&&(M=new U(M,an,null,t,G),V.push({event:M,listeners:hn}))}}if((e&7)===0){n:{if(M=n==="mouseover"||n==="pointerover",U=n==="mouseout"||n==="pointerout",M&&t!==Sr&&(an=t.relatedTarget||t.fromElement)&&(Nl(an)||an[Cl]))break n;if((U||M)&&(M=G.window===G?G:(M=G.ownerDocument)?M.defaultView||M.parentWindow:window,U?(an=t.relatedTarget||t.toElement,U=N,an=an?Nl(an):null,an!==null&&(Xn=m(an),hn=an.tag,an!==Xn||hn!==5&&hn!==27&&hn!==6)&&(an=null)):(U=null,an=N),U!==an)){if(hn=Kc,j="onMouseLeave",R="onMouseEnter",A="mouse",(n==="pointerout"||n==="pointerover")&&(hn=Wc,j="onPointerLeave",R="onPointerEnter",A="pointer"),Xn=U==null?M:Ri(U),C=an==null?M:Ri(an),M=new hn(j,A+"leave",U,t,G),M.target=Xn,M.relatedTarget=C,j=null,Nl(G)===N&&(hn=new hn(R,A+"enter",an,t,G),hn.target=C,hn.relatedTarget=Xn,j=hn),Xn=j,U&&an)e:{for(hn=c_,R=U,A=an,C=0,j=R;j;j=hn(j))C++;j=0;for(var fn=A;fn;fn=hn(fn))j++;for(;0<C-j;)R=hn(R),C--;for(;0<j-C;)A=hn(A),j--;for(;C--;){if(R===A||A!==null&&R===A.alternate){hn=R;break e}R=hn(R),A=hn(A)}hn=null}else hn=null;U!==null&&qd(V,M,U,hn,!1),an!==null&&Xn!==null&&qd(V,Xn,an,hn,!0)}}n:{if(M=N?Ri(N):window,U=M.nodeName&&M.nodeName.toLowerCase(),U==="select"||U==="input"&&M.type==="file")var Nn=uf;else if(lf(M))if(rf)Nn=Ey;else{Nn=vy;var rn=_y}else U=M.nodeName,!U||U.toLowerCase()!=="input"||M.type!=="checkbox"&&M.type!=="radio"?N&&Tr(N.elementType)&&(Nn=uf):Nn=by;if(Nn&&(Nn=Nn(n,N))){af(V,Nn,t,G);break n}rn&&rn(n,M,N),n==="focusout"&&N&&M.type==="number"&&N.memoizedProps.value!=null&&xr(M,"number",M.value)}switch(rn=N?Ri(N):window,n){case"focusin":(lf(rn)||rn.contentEditable==="true")&&(Xl=rn,Br=N,Bi=null);break;case"focusout":Bi=Br=Xl=null;break;case"mousedown":Gr=!0;break;case"contextmenu":case"mouseup":case"dragend":Gr=!1,pf(V,t,G);break;case"selectionchange":if(Ty)break;case"keydown":case"keyup":pf(V,t,G)}var vn;if(Or)n:{switch(n){case"compositionstart":var Rn="onCompositionStart";break n;case"compositionend":Rn="onCompositionEnd";break n;case"compositionupdate":Rn="onCompositionUpdate";break n}Rn=void 0}else Il?ef(n,t)&&(Rn="onCompositionEnd"):n==="keydown"&&t.keyCode===229&&(Rn="onCompositionStart");Rn&&($c&&t.locale!=="ko"&&(Il||Rn!=="onCompositionStart"?Rn==="onCompositionEnd"&&Il&&(vn=Fc()):(Mt=G,Rr="value"in Mt?Mt.value:Mt.textContent,Il=!0)),rn=Uu(N,Rn),0<rn.length&&(Rn=new Jc(Rn,n,null,t,G),V.push({event:Rn,listeners:rn}),vn?Rn.data=vn:(vn=tf(t),vn!==null&&(Rn.data=vn)))),(vn=dy?hy(n,t):py(n,t))&&(Rn=Uu(N,"onBeforeInput"),0<Rn.length&&(rn=new Jc("onBeforeInput","beforeinput",null,t,G),V.push({event:rn,listeners:Rn}),rn.data=vn)),u_(V,n,N,t,G)}Hd(V,e)})}function sa(n,e,t){return{instance:n,listener:e,currentTarget:t}}function Uu(n,e){for(var t=e+"Capture",i=[];n!==null;){var s=n,o=s.stateNode;if(s=s.tag,s!==5&&s!==26&&s!==27||o===null||(s=wi(n,t),s!=null&&i.unshift(sa(n,s,o)),s=wi(n,e),s!=null&&i.push(sa(n,s,o))),n.tag===3)return i;n=n.return}return[]}function c_(n){if(n===null)return null;do n=n.return;while(n&&n.tag!==5&&n.tag!==27);return n||null}function qd(n,e,t,i,s){for(var o=e._reactName,g=[];t!==null&&t!==i;){var v=t,S=v.alternate,N=v.stateNode;if(v=v.tag,S!==null&&S===i)break;v!==5&&v!==26&&v!==27||N===null||(S=N,s?(N=wi(t,o),N!=null&&g.unshift(sa(t,N,S))):s||(N=wi(t,o),N!=null&&g.push(sa(t,N,S)))),t=t.return}g.length!==0&&n.push({event:e,listeners:g})}var f_=/\r\n?/g,m_=/\u0000|\uFFFD/g;function Vd(n){return(typeof n=="string"?n:""+n).replace(f_,`
`).replace(m_,"")}function Yd(n,e){return e=Vd(e),Vd(n)===e}function In(n,e,t,i,s,o){switch(t){case"children":typeof i=="string"?e==="body"||e==="textarea"&&i===""||Ul(n,i):(typeof i=="number"||typeof i=="bigint")&&e!=="body"&&Ul(n,""+i);break;case"className":Xa(n,"class",i);break;case"tabIndex":Xa(n,"tabindex",i);break;case"dir":case"role":case"viewBox":case"width":case"height":Xa(n,t,i);break;case"style":Vc(n,i,o);break;case"data":if(e!=="object"){Xa(n,"data",i);break}case"src":case"href":if(i===""&&(e!=="a"||t!=="href")){n.removeAttribute(t);break}if(i==null||typeof i=="function"||typeof i=="symbol"||typeof i=="boolean"){n.removeAttribute(t);break}i=ja(""+i),n.setAttribute(t,i);break;case"action":case"formAction":if(typeof i=="function"){n.setAttribute(t,"javascript:throw new Error('A React form was unexpectedly submitted. If you called form.submit() manually, consider using form.requestSubmit() instead. If you\\'re trying to use event.stopPropagation() in a submit event handler, consider also calling event.preventDefault().')");break}else typeof o=="function"&&(t==="formAction"?(e!=="input"&&In(n,e,"name",s.name,s,null),In(n,e,"formEncType",s.formEncType,s,null),In(n,e,"formMethod",s.formMethod,s,null),In(n,e,"formTarget",s.formTarget,s,null)):(In(n,e,"encType",s.encType,s,null),In(n,e,"method",s.method,s,null),In(n,e,"target",s.target,s,null)));if(i==null||typeof i=="symbol"||typeof i=="boolean"){n.removeAttribute(t);break}i=ja(""+i),n.setAttribute(t,i);break;case"onClick":i!=null&&(n.onclick=ht);break;case"onScroll":i!=null&&Sn("scroll",n);break;case"onScrollEnd":i!=null&&Sn("scrollend",n);break;case"dangerouslySetInnerHTML":if(i!=null){if(typeof i!="object"||!("__html"in i))throw Error(r(61));if(t=i.__html,t!=null){if(s.children!=null)throw Error(r(60));n.innerHTML=t}}break;case"multiple":n.multiple=i&&typeof i!="function"&&typeof i!="symbol";break;case"muted":n.muted=i&&typeof i!="function"&&typeof i!="symbol";break;case"suppressContentEditableWarning":case"suppressHydrationWarning":case"defaultValue":case"defaultChecked":case"innerHTML":case"ref":break;case"autoFocus":break;case"xlinkHref":if(i==null||typeof i=="function"||typeof i=="boolean"||typeof i=="symbol"){n.removeAttribute("xlink:href");break}t=ja(""+i),n.setAttributeNS("http://www.w3.org/1999/xlink","xlink:href",t);break;case"contentEditable":case"spellCheck":case"draggable":case"value":case"autoReverse":case"externalResourcesRequired":case"focusable":case"preserveAlpha":i!=null&&typeof i!="function"&&typeof i!="symbol"?n.setAttribute(t,""+i):n.removeAttribute(t);break;case"inert":case"allowFullScreen":case"async":case"autoPlay":case"controls":case"default":case"defer":case"disabled":case"disablePictureInPicture":case"disableRemotePlayback":case"formNoValidate":case"hidden":case"loop":case"noModule":case"noValidate":case"open":case"playsInline":case"readOnly":case"required":case"reversed":case"scoped":case"seamless":case"itemScope":i&&typeof i!="function"&&typeof i!="symbol"?n.setAttribute(t,""):n.removeAttribute(t);break;case"capture":case"download":i===!0?n.setAttribute(t,""):i!==!1&&i!=null&&typeof i!="function"&&typeof i!="symbol"?n.setAttribute(t,i):n.removeAttribute(t);break;case"cols":case"rows":case"size":case"span":i!=null&&typeof i!="function"&&typeof i!="symbol"&&!isNaN(i)&&1<=i?n.setAttribute(t,i):n.removeAttribute(t);break;case"rowSpan":case"start":i==null||typeof i=="function"||typeof i=="symbol"||isNaN(i)?n.removeAttribute(t):n.setAttribute(t,i);break;case"popover":Sn("beforetoggle",n),Sn("toggle",n),Ia(n,"popover",i);break;case"xlinkActuate":dt(n,"http://www.w3.org/1999/xlink","xlink:actuate",i);break;case"xlinkArcrole":dt(n,"http://www.w3.org/1999/xlink","xlink:arcrole",i);break;case"xlinkRole":dt(n,"http://www.w3.org/1999/xlink","xlink:role",i);break;case"xlinkShow":dt(n,"http://www.w3.org/1999/xlink","xlink:show",i);break;case"xlinkTitle":dt(n,"http://www.w3.org/1999/xlink","xlink:title",i);break;case"xlinkType":dt(n,"http://www.w3.org/1999/xlink","xlink:type",i);break;case"xmlBase":dt(n,"http://www.w3.org/XML/1998/namespace","xml:base",i);break;case"xmlLang":dt(n,"http://www.w3.org/XML/1998/namespace","xml:lang",i);break;case"xmlSpace":dt(n,"http://www.w3.org/XML/1998/namespace","xml:space",i);break;case"is":Ia(n,"is",i);break;case"innerText":case"textContent":break;default:(!(2<t.length)||t[0]!=="o"&&t[0]!=="O"||t[1]!=="n"&&t[1]!=="N")&&(t=Xg.get(t)||t,Ia(n,t,i))}}function oo(n,e,t,i,s,o){switch(t){case"style":Vc(n,i,o);break;case"dangerouslySetInnerHTML":if(i!=null){if(typeof i!="object"||!("__html"in i))throw Error(r(61));if(t=i.__html,t!=null){if(s.children!=null)throw Error(r(60));n.innerHTML=t}}break;case"children":typeof i=="string"?Ul(n,i):(typeof i=="number"||typeof i=="bigint")&&Ul(n,""+i);break;case"onScroll":i!=null&&Sn("scroll",n);break;case"onScrollEnd":i!=null&&Sn("scrollend",n);break;case"onClick":i!=null&&(n.onclick=ht);break;case"suppressContentEditableWarning":case"suppressHydrationWarning":case"innerHTML":case"ref":break;case"innerText":case"textContent":break;default:if(!Lc.hasOwnProperty(t))n:{if(t[0]==="o"&&t[1]==="n"&&(s=t.endsWith("Capture"),e=t.slice(2,s?t.length-7:void 0),o=n[xe]||null,o=o!=null?o[t]:null,typeof o=="function"&&n.removeEventListener(e,o,s),typeof i=="function")){typeof o!="function"&&o!==null&&(t in n?n[t]=null:n.hasAttribute(t)&&n.removeAttribute(t)),n.addEventListener(e,i,s);break n}t in n?n[t]=i:i===!0?n.setAttribute(t,""):Ia(n,t,i)}}}function me(n,e,t){switch(e){case"div":case"span":case"svg":case"path":case"a":case"g":case"p":case"li":break;case"img":Sn("error",n),Sn("load",n);var i=!1,s=!1,o;for(o in t)if(t.hasOwnProperty(o)){var g=t[o];if(g!=null)switch(o){case"src":i=!0;break;case"srcSet":s=!0;break;case"children":case"dangerouslySetInnerHTML":throw Error(r(137,e));default:In(n,e,o,g,t,null)}}s&&In(n,e,"srcSet",t.srcSet,t,null),i&&In(n,e,"src",t.src,t,null);return;case"input":Sn("invalid",n);var v=o=g=s=null,S=null,N=null;for(i in t)if(t.hasOwnProperty(i)){var G=t[i];if(G!=null)switch(i){case"name":s=G;break;case"type":g=G;break;case"checked":S=G;break;case"defaultChecked":N=G;break;case"value":o=G;break;case"defaultValue":v=G;break;case"children":case"dangerouslySetInnerHTML":if(G!=null)throw Error(r(137,e));break;default:In(n,e,i,G,t,null)}}Xc(n,o,v,S,N,g,s,!1);return;case"select":Sn("invalid",n),i=g=o=null;for(s in t)if(t.hasOwnProperty(s)&&(v=t[s],v!=null))switch(s){case"value":o=v;break;case"defaultValue":g=v;break;case"multiple":i=v;default:In(n,e,s,v,t,null)}e=o,t=g,n.multiple=!!i,e!=null?Ll(n,!!i,e,!1):t!=null&&Ll(n,!!i,t,!0);return;case"textarea":Sn("invalid",n),o=s=i=null;for(g in t)if(t.hasOwnProperty(g)&&(v=t[g],v!=null))switch(g){case"value":i=v;break;case"defaultValue":s=v;break;case"children":o=v;break;case"dangerouslySetInnerHTML":if(v!=null)throw Error(r(91));break;default:In(n,e,g,v,t,null)}jc(n,i,s,o);return;case"option":for(S in t)if(t.hasOwnProperty(S)&&(i=t[S],i!=null))switch(S){case"selected":n.selected=i&&typeof i!="function"&&typeof i!="symbol";break;default:In(n,e,S,i,t,null)}return;case"dialog":Sn("beforetoggle",n),Sn("toggle",n),Sn("cancel",n),Sn("close",n);break;case"iframe":case"object":Sn("load",n);break;case"video":case"audio":for(i=0;i<ra.length;i++)Sn(ra[i],n);break;case"image":Sn("error",n),Sn("load",n);break;case"details":Sn("toggle",n);break;case"embed":case"source":case"link":Sn("error",n),Sn("load",n);case"area":case"base":case"br":case"col":case"hr":case"keygen":case"meta":case"param":case"track":case"wbr":case"menuitem":for(N in t)if(t.hasOwnProperty(N)&&(i=t[N],i!=null))switch(N){case"children":case"dangerouslySetInnerHTML":throw Error(r(137,e));default:In(n,e,N,i,t,null)}return;default:if(Tr(e)){for(G in t)t.hasOwnProperty(G)&&(i=t[G],i!==void 0&&oo(n,e,G,i,t,void 0));return}}for(v in t)t.hasOwnProperty(v)&&(i=t[v],i!=null&&In(n,e,v,i,t,null))}function d_(n,e,t,i){switch(e){case"div":case"span":case"svg":case"path":case"a":case"g":case"p":case"li":break;case"input":var s=null,o=null,g=null,v=null,S=null,N=null,G=null;for(U in t){var V=t[U];if(t.hasOwnProperty(U)&&V!=null)switch(U){case"checked":break;case"value":break;case"defaultValue":S=V;default:i.hasOwnProperty(U)||In(n,e,U,null,i,V)}}for(var M in i){var U=i[M];if(V=t[M],i.hasOwnProperty(M)&&(U!=null||V!=null))switch(M){case"type":o=U;break;case"name":s=U;break;case"checked":N=U;break;case"defaultChecked":G=U;break;case"value":g=U;break;case"defaultValue":v=U;break;case"children":case"dangerouslySetInnerHTML":if(U!=null)throw Error(r(137,e));break;default:U!==V&&In(n,e,M,U,i,V)}}Er(n,g,v,S,N,G,o,s);return;case"select":U=g=v=M=null;for(o in t)if(S=t[o],t.hasOwnProperty(o)&&S!=null)switch(o){case"value":break;case"multiple":U=S;default:i.hasOwnProperty(o)||In(n,e,o,null,i,S)}for(s in i)if(o=i[s],S=t[s],i.hasOwnProperty(s)&&(o!=null||S!=null))switch(s){case"value":M=o;break;case"defaultValue":v=o;break;case"multiple":g=o;default:o!==S&&In(n,e,s,o,i,S)}e=v,t=g,i=U,M!=null?Ll(n,!!t,M,!1):!!i!=!!t&&(e!=null?Ll(n,!!t,e,!0):Ll(n,!!t,t?[]:"",!1));return;case"textarea":U=M=null;for(v in t)if(s=t[v],t.hasOwnProperty(v)&&s!=null&&!i.hasOwnProperty(v))switch(v){case"value":break;case"children":break;default:In(n,e,v,null,i,s)}for(g in i)if(s=i[g],o=t[g],i.hasOwnProperty(g)&&(s!=null||o!=null))switch(g){case"value":M=s;break;case"defaultValue":U=s;break;case"children":break;case"dangerouslySetInnerHTML":if(s!=null)throw Error(r(91));break;default:s!==o&&In(n,e,g,s,i,o)}Hc(n,M,U);return;case"option":for(var an in t)if(M=t[an],t.hasOwnProperty(an)&&M!=null&&!i.hasOwnProperty(an))switch(an){case"selected":n.selected=!1;break;default:In(n,e,an,null,i,M)}for(S in i)if(M=i[S],U=t[S],i.hasOwnProperty(S)&&M!==U&&(M!=null||U!=null))switch(S){case"selected":n.selected=M&&typeof M!="function"&&typeof M!="symbol";break;default:In(n,e,S,M,i,U)}return;case"img":case"link":case"area":case"base":case"br":case"col":case"embed":case"hr":case"keygen":case"meta":case"param":case"source":case"track":case"wbr":case"menuitem":for(var hn in t)M=t[hn],t.hasOwnProperty(hn)&&M!=null&&!i.hasOwnProperty(hn)&&In(n,e,hn,null,i,M);for(N in i)if(M=i[N],U=t[N],i.hasOwnProperty(N)&&M!==U&&(M!=null||U!=null))switch(N){case"children":case"dangerouslySetInnerHTML":if(M!=null)throw Error(r(137,e));break;default:In(n,e,N,M,i,U)}return;default:if(Tr(e)){for(var Xn in t)M=t[Xn],t.hasOwnProperty(Xn)&&M!==void 0&&!i.hasOwnProperty(Xn)&&oo(n,e,Xn,void 0,i,M);for(G in i)M=i[G],U=t[G],!i.hasOwnProperty(G)||M===U||M===void 0&&U===void 0||oo(n,e,G,M,i,U);return}}for(var R in t)M=t[R],t.hasOwnProperty(R)&&M!=null&&!i.hasOwnProperty(R)&&In(n,e,R,null,i,M);for(V in i)M=i[V],U=t[V],!i.hasOwnProperty(V)||M===U||M==null&&U==null||In(n,e,V,M,i,U)}function Qd(n){switch(n){case"css":case"script":case"font":case"img":case"image":case"input":case"link":return!0;default:return!1}}function h_(){if(typeof performance.getEntriesByType=="function"){for(var n=0,e=0,t=performance.getEntriesByType("resource"),i=0;i<t.length;i++){var s=t[i],o=s.transferSize,g=s.initiatorType,v=s.duration;if(o&&v&&Qd(g)){for(g=0,v=s.responseEnd,i+=1;i<t.length;i++){var S=t[i],N=S.startTime;if(N>v)break;var G=S.transferSize,V=S.initiatorType;G&&Qd(V)&&(S=S.responseEnd,g+=G*(S<v?1:(v-N)/(S-N)))}if(--i,e+=8*(o+g)/(s.duration/1e3),n++,10<n)break}}if(0<n)return e/n/1e6}return navigator.connection&&(n=navigator.connection.downlink,typeof n=="number")?n:5}var co=null,fo=null;function Bu(n){return n.nodeType===9?n:n.ownerDocument}function Fd(n){switch(n){case"http://www.w3.org/2000/svg":return 1;case"http://www.w3.org/1998/Math/MathML":return 2;default:return 0}}function Zd(n,e){if(n===0)switch(e){case"svg":return 1;case"math":return 2;default:return 0}return n===1&&e==="foreignObject"?0:n}function mo(n,e){return n==="textarea"||n==="noscript"||typeof e.children=="string"||typeof e.children=="number"||typeof e.children=="bigint"||typeof e.dangerouslySetInnerHTML=="object"&&e.dangerouslySetInnerHTML!==null&&e.dangerouslySetInnerHTML.__html!=null}var ho=null;function p_(){var n=window.event;return n&&n.type==="popstate"?n===ho?!1:(ho=n,!0):(ho=null,!1)}var Kd=typeof setTimeout=="function"?setTimeout:void 0,g_=typeof clearTimeout=="function"?clearTimeout:void 0,Jd=typeof Promise=="function"?Promise:void 0,y_=typeof queueMicrotask=="function"?queueMicrotask:typeof Jd<"u"?function(n){return Jd.resolve(null).then(n).catch(__)}:Kd;function __(n){setTimeout(function(){throw n})}function Wt(n){return n==="head"}function Wd(n,e){var t=e,i=0;do{var s=t.nextSibling;if(n.removeChild(t),s&&s.nodeType===8)if(t=s.data,t==="/$"||t==="/&"){if(i===0){n.removeChild(s),di(e);return}i--}else if(t==="$"||t==="$?"||t==="$~"||t==="$!"||t==="&")i++;else if(t==="html")oa(n.ownerDocument.documentElement);else if(t==="head"){t=n.ownerDocument.head,oa(t);for(var o=t.firstChild;o;){var g=o.nextSibling,v=o.nodeName;o[zi]||v==="SCRIPT"||v==="STYLE"||v==="LINK"&&o.rel.toLowerCase()==="stylesheet"||t.removeChild(o),o=g}}else t==="body"&&oa(n.ownerDocument.body);t=s}while(t);di(e)}function $d(n,e){var t=n;n=0;do{var i=t.nextSibling;if(t.nodeType===1?e?(t._stashedDisplay=t.style.display,t.style.display="none"):(t.style.display=t._stashedDisplay||"",t.getAttribute("style")===""&&t.removeAttribute("style")):t.nodeType===3&&(e?(t._stashedText=t.nodeValue,t.nodeValue=""):t.nodeValue=t._stashedText||""),i&&i.nodeType===8)if(t=i.data,t==="/$"){if(n===0)break;n--}else t!=="$"&&t!=="$?"&&t!=="$~"&&t!=="$!"||n++;t=i}while(t)}function po(n){var e=n.firstChild;for(e&&e.nodeType===10&&(e=e.nextSibling);e;){var t=e;switch(e=e.nextSibling,t.nodeName){case"HTML":case"HEAD":case"BODY":po(t),vr(t);continue;case"SCRIPT":case"STYLE":continue;case"LINK":if(t.rel.toLowerCase()==="stylesheet")continue}n.removeChild(t)}}function v_(n,e,t,i){for(;n.nodeType===1;){var s=t;if(n.nodeName.toLowerCase()!==e.toLowerCase()){if(!i&&(n.nodeName!=="INPUT"||n.type!=="hidden"))break}else if(i){if(!n[zi])switch(e){case"meta":if(!n.hasAttribute("itemprop"))break;return n;case"link":if(o=n.getAttribute("rel"),o==="stylesheet"&&n.hasAttribute("data-precedence"))break;if(o!==s.rel||n.getAttribute("href")!==(s.href==null||s.href===""?null:s.href)||n.getAttribute("crossorigin")!==(s.crossOrigin==null?null:s.crossOrigin)||n.getAttribute("title")!==(s.title==null?null:s.title))break;return n;case"style":if(n.hasAttribute("data-precedence"))break;return n;case"script":if(o=n.getAttribute("src"),(o!==(s.src==null?null:s.src)||n.getAttribute("type")!==(s.type==null?null:s.type)||n.getAttribute("crossorigin")!==(s.crossOrigin==null?null:s.crossOrigin))&&o&&n.hasAttribute("async")&&!n.hasAttribute("itemprop"))break;return n;default:return n}}else if(e==="input"&&n.type==="hidden"){var o=s.name==null?null:""+s.name;if(s.type==="hidden"&&n.getAttribute("name")===o)return n}else return n;if(n=Je(n.nextSibling),n===null)break}return null}function b_(n,e,t){if(e==="")return null;for(;n.nodeType!==3;)if((n.nodeType!==1||n.nodeName!=="INPUT"||n.type!=="hidden")&&!t||(n=Je(n.nextSibling),n===null))return null;return n}function Pd(n,e){for(;n.nodeType!==8;)if((n.nodeType!==1||n.nodeName!=="INPUT"||n.type!=="hidden")&&!e||(n=Je(n.nextSibling),n===null))return null;return n}function go(n){return n.data==="$?"||n.data==="$~"}function yo(n){return n.data==="$!"||n.data==="$?"&&n.ownerDocument.readyState!=="loading"}function E_(n,e){var t=n.ownerDocument;if(n.data==="$~")n._reactRetry=e;else if(n.data!=="$?"||t.readyState!=="loading")e();else{var i=function(){e(),t.removeEventListener("DOMContentLoaded",i)};t.addEventListener("DOMContentLoaded",i),n._reactRetry=i}}function Je(n){for(;n!=null;n=n.nextSibling){var e=n.nodeType;if(e===1||e===3)break;if(e===8){if(e=n.data,e==="$"||e==="$!"||e==="$?"||e==="$~"||e==="&"||e==="F!"||e==="F")break;if(e==="/$"||e==="/&")return null}}return n}var _o=null;function nh(n){n=n.nextSibling;for(var e=0;n;){if(n.nodeType===8){var t=n.data;if(t==="/$"||t==="/&"){if(e===0)return Je(n.nextSibling);e--}else t!=="$"&&t!=="$!"&&t!=="$?"&&t!=="$~"&&t!=="&"||e++}n=n.nextSibling}return null}function eh(n){n=n.previousSibling;for(var e=0;n;){if(n.nodeType===8){var t=n.data;if(t==="$"||t==="$!"||t==="$?"||t==="$~"||t==="&"){if(e===0)return n;e--}else t!=="/$"&&t!=="/&"||e++}n=n.previousSibling}return null}function th(n,e,t){switch(e=Bu(t),n){case"html":if(n=e.documentElement,!n)throw Error(r(452));return n;case"head":if(n=e.head,!n)throw Error(r(453));return n;case"body":if(n=e.body,!n)throw Error(r(454));return n;default:throw Error(r(451))}}function oa(n){for(var e=n.attributes;e.length;)n.removeAttributeNode(e[0]);vr(n)}var We=new Map,lh=new Set;function Gu(n){return typeof n.getRootNode=="function"?n.getRootNode():n.nodeType===9?n:n.ownerDocument}var Ct=Q.d;Q.d={f:x_,r:T_,D:S_,C:k_,L:A_,m:z_,X:w_,S:R_,M:C_};function x_(){var n=Ct.f(),e=wu();return n||e}function T_(n){var e=Dl(n);e!==null&&e.tag===5&&e.type==="form"?bm(e):Ct.r(n)}var ci=typeof document>"u"?null:document;function ih(n,e,t){var i=ci;if(i&&typeof e=="string"&&e){var s=qe(e);s='link[rel="'+n+'"][href="'+s+'"]',typeof t=="string"&&(s+='[crossorigin="'+t+'"]'),lh.has(s)||(lh.add(s),n={rel:n,crossOrigin:t,href:e},i.querySelector(s)===null&&(e=i.createElement("link"),me(e,"link",n),ue(e),i.head.appendChild(e)))}}function S_(n){Ct.D(n),ih("dns-prefetch",n,null)}function k_(n,e){Ct.C(n,e),ih("preconnect",n,e)}function A_(n,e,t){Ct.L(n,e,t);var i=ci;if(i&&n&&e){var s='link[rel="preload"][as="'+qe(e)+'"]';e==="image"&&t&&t.imageSrcSet?(s+='[imagesrcset="'+qe(t.imageSrcSet)+'"]',typeof t.imageSizes=="string"&&(s+='[imagesizes="'+qe(t.imageSizes)+'"]')):s+='[href="'+qe(n)+'"]';var o=s;switch(e){case"style":o=fi(n);break;case"script":o=mi(n)}We.has(o)||(n=y({rel:"preload",href:e==="image"&&t&&t.imageSrcSet?void 0:n,as:e},t),We.set(o,n),i.querySelector(s)!==null||e==="style"&&i.querySelector(ca(o))||e==="script"&&i.querySelector(fa(o))||(e=i.createElement("link"),me(e,"link",n),ue(e),i.head.appendChild(e)))}}function z_(n,e){Ct.m(n,e);var t=ci;if(t&&n){var i=e&&typeof e.as=="string"?e.as:"script",s='link[rel="modulepreload"][as="'+qe(i)+'"][href="'+qe(n)+'"]',o=s;switch(i){case"audioworklet":case"paintworklet":case"serviceworker":case"sharedworker":case"worker":case"script":o=mi(n)}if(!We.has(o)&&(n=y({rel:"modulepreload",href:n},e),We.set(o,n),t.querySelector(s)===null)){switch(i){case"audioworklet":case"paintworklet":case"serviceworker":case"sharedworker":case"worker":case"script":if(t.querySelector(fa(o)))return}i=t.createElement("link"),me(i,"link",n),ue(i),t.head.appendChild(i)}}}function R_(n,e,t){Ct.S(n,e,t);var i=ci;if(i&&n){var s=Ol(i).hoistableStyles,o=fi(n);e=e||"default";var g=s.get(o);if(!g){var v={loading:0,preload:null};if(g=i.querySelector(ca(o)))v.loading=5;else{n=y({rel:"stylesheet",href:n,"data-precedence":e},t),(t=We.get(o))&&vo(n,t);var S=g=i.createElement("link");ue(S),me(S,"link",n),S._p=new Promise(function(N,G){S.onload=N,S.onerror=G}),S.addEventListener("load",function(){v.loading|=1}),S.addEventListener("error",function(){v.loading|=2}),v.loading|=4,Iu(g,e,i)}g={type:"stylesheet",instance:g,count:1,state:v},s.set(o,g)}}}function w_(n,e){Ct.X(n,e);var t=ci;if(t&&n){var i=Ol(t).hoistableScripts,s=mi(n),o=i.get(s);o||(o=t.querySelector(fa(s)),o||(n=y({src:n,async:!0},e),(e=We.get(s))&&bo(n,e),o=t.createElement("script"),ue(o),me(o,"link",n),t.head.appendChild(o)),o={type:"script",instance:o,count:1,state:null},i.set(s,o))}}function C_(n,e){Ct.M(n,e);var t=ci;if(t&&n){var i=Ol(t).hoistableScripts,s=mi(n),o=i.get(s);o||(o=t.querySelector(fa(s)),o||(n=y({src:n,async:!0,type:"module"},e),(e=We.get(s))&&bo(n,e),o=t.createElement("script"),ue(o),me(o,"link",n),t.head.appendChild(o)),o={type:"script",instance:o,count:1,state:null},i.set(s,o))}}function ah(n,e,t,i){var s=(s=cn.current)?Gu(s):null;if(!s)throw Error(r(446));switch(n){case"meta":case"title":return null;case"style":return typeof t.precedence=="string"&&typeof t.href=="string"?(e=fi(t.href),t=Ol(s).hoistableStyles,i=t.get(e),i||(i={type:"style",instance:null,count:0,state:null},t.set(e,i)),i):{type:"void",instance:null,count:0,state:null};case"link":if(t.rel==="stylesheet"&&typeof t.href=="string"&&typeof t.precedence=="string"){n=fi(t.href);var o=Ol(s).hoistableStyles,g=o.get(n);if(g||(s=s.ownerDocument||s,g={type:"stylesheet",instance:null,count:0,state:{loading:0,preload:null}},o.set(n,g),(o=s.querySelector(ca(n)))&&!o._p&&(g.instance=o,g.state.loading=5),We.has(n)||(t={rel:"preload",as:"style",href:t.href,crossOrigin:t.crossOrigin,integrity:t.integrity,media:t.media,hrefLang:t.hrefLang,referrerPolicy:t.referrerPolicy},We.set(n,t),o||N_(s,n,t,g.state))),e&&i===null)throw Error(r(528,""));return g}if(e&&i!==null)throw Error(r(529,""));return null;case"script":return e=t.async,t=t.src,typeof t=="string"&&e&&typeof e!="function"&&typeof e!="symbol"?(e=mi(t),t=Ol(s).hoistableScripts,i=t.get(e),i||(i={type:"script",instance:null,count:0,state:null},t.set(e,i)),i):{type:"void",instance:null,count:0,state:null};default:throw Error(r(444,n))}}function fi(n){return'href="'+qe(n)+'"'}function ca(n){return'link[rel="stylesheet"]['+n+"]"}function uh(n){return y({},n,{"data-precedence":n.precedence,precedence:null})}function N_(n,e,t,i){n.querySelector('link[rel="preload"][as="style"]['+e+"]")?i.loading=1:(e=n.createElement("link"),i.preload=e,e.addEventListener("load",function(){return i.loading|=1}),e.addEventListener("error",function(){return i.loading|=2}),me(e,"link",t),ue(e),n.head.appendChild(e))}function mi(n){return'[src="'+qe(n)+'"]'}function fa(n){return"script[async]"+n}function rh(n,e,t){if(e.count++,e.instance===null)switch(e.type){case"style":var i=n.querySelector('style[data-href~="'+qe(t.href)+'"]');if(i)return e.instance=i,ue(i),i;var s=y({},t,{"data-href":t.href,"data-precedence":t.precedence,href:null,precedence:null});return i=(n.ownerDocument||n).createElement("style"),ue(i),me(i,"style",s),Iu(i,t.precedence,n),e.instance=i;case"stylesheet":s=fi(t.href);var o=n.querySelector(ca(s));if(o)return e.state.loading|=4,e.instance=o,ue(o),o;i=uh(t),(s=We.get(s))&&vo(i,s),o=(n.ownerDocument||n).createElement("link"),ue(o);var g=o;return g._p=new Promise(function(v,S){g.onload=v,g.onerror=S}),me(o,"link",i),e.state.loading|=4,Iu(o,t.precedence,n),e.instance=o;case"script":return o=mi(t.src),(s=n.querySelector(fa(o)))?(e.instance=s,ue(s),s):(i=t,(s=We.get(o))&&(i=y({},t),bo(i,s)),n=n.ownerDocument||n,s=n.createElement("script"),ue(s),me(s,"link",i),n.head.appendChild(s),e.instance=s);case"void":return null;default:throw Error(r(443,e.type))}else e.type==="stylesheet"&&(e.state.loading&4)===0&&(i=e.instance,e.state.loading|=4,Iu(i,t.precedence,n));return e.instance}function Iu(n,e,t){for(var i=t.querySelectorAll('link[rel="stylesheet"][data-precedence],style[data-precedence]'),s=i.length?i[i.length-1]:null,o=s,g=0;g<i.length;g++){var v=i[g];if(v.dataset.precedence===e)o=v;else if(o!==s)break}o?o.parentNode.insertBefore(n,o.nextSibling):(e=t.nodeType===9?t.head:t,e.insertBefore(n,e.firstChild))}function vo(n,e){n.crossOrigin==null&&(n.crossOrigin=e.crossOrigin),n.referrerPolicy==null&&(n.referrerPolicy=e.referrerPolicy),n.title==null&&(n.title=e.title)}function bo(n,e){n.crossOrigin==null&&(n.crossOrigin=e.crossOrigin),n.referrerPolicy==null&&(n.referrerPolicy=e.referrerPolicy),n.integrity==null&&(n.integrity=e.integrity)}var Xu=null;function sh(n,e,t){if(Xu===null){var i=new Map,s=Xu=new Map;s.set(t,i)}else s=Xu,i=s.get(t),i||(i=new Map,s.set(t,i));if(i.has(n))return i;for(i.set(n,null),t=t.getElementsByTagName(n),s=0;s<t.length;s++){var o=t[s];if(!(o[zi]||o[se]||n==="link"&&o.getAttribute("rel")==="stylesheet")&&o.namespaceURI!=="http://www.w3.org/2000/svg"){var g=o.getAttribute(e)||"";g=n+g;var v=i.get(g);v?v.push(o):i.set(g,[o])}}return i}function oh(n,e,t){n=n.ownerDocument||n,n.head.insertBefore(t,e==="title"?n.querySelector("head > title"):null)}function D_(n,e,t){if(t===1||e.itemProp!=null)return!1;switch(n){case"meta":case"title":return!0;case"style":if(typeof e.precedence!="string"||typeof e.href!="string"||e.href==="")break;return!0;case"link":if(typeof e.rel!="string"||typeof e.href!="string"||e.href===""||e.onLoad||e.onError)break;switch(e.rel){case"stylesheet":return n=e.disabled,typeof e.precedence=="string"&&n==null;default:return!0}case"script":if(e.async&&typeof e.async!="function"&&typeof e.async!="symbol"&&!e.onLoad&&!e.onError&&e.src&&typeof e.src=="string")return!0}return!1}function ch(n){return!(n.type==="stylesheet"&&(n.state.loading&3)===0)}function O_(n,e,t,i){if(t.type==="stylesheet"&&(typeof i.media!="string"||matchMedia(i.media).matches!==!1)&&(t.state.loading&4)===0){if(t.instance===null){var s=fi(i.href),o=e.querySelector(ca(s));if(o){e=o._p,e!==null&&typeof e=="object"&&typeof e.then=="function"&&(n.count++,n=Hu.bind(n),e.then(n,n)),t.state.loading|=4,t.instance=o,ue(o);return}o=e.ownerDocument||e,i=uh(i),(s=We.get(s))&&vo(i,s),o=o.createElement("link"),ue(o);var g=o;g._p=new Promise(function(v,S){g.onload=v,g.onerror=S}),me(o,"link",i),t.instance=o}n.stylesheets===null&&(n.stylesheets=new Map),n.stylesheets.set(t,e),(e=t.state.preload)&&(t.state.loading&3)===0&&(n.count++,t=Hu.bind(n),e.addEventListener("load",t),e.addEventListener("error",t))}}var Eo=0;function M_(n,e){return n.stylesheets&&n.count===0&&qu(n,n.stylesheets),0<n.count||0<n.imgCount?function(t){var i=setTimeout(function(){if(n.stylesheets&&qu(n,n.stylesheets),n.unsuspend){var o=n.unsuspend;n.unsuspend=null,o()}},6e4+e);0<n.imgBytes&&Eo===0&&(Eo=62500*h_());var s=setTimeout(function(){if(n.waitingForImages=!1,n.count===0&&(n.stylesheets&&qu(n,n.stylesheets),n.unsuspend)){var o=n.unsuspend;n.unsuspend=null,o()}},(n.imgBytes>Eo?50:800)+e);return n.unsuspend=t,function(){n.unsuspend=null,clearTimeout(i),clearTimeout(s)}}:null}function Hu(){if(this.count--,this.count===0&&(this.imgCount===0||!this.waitingForImages)){if(this.stylesheets)qu(this,this.stylesheets);else if(this.unsuspend){var n=this.unsuspend;this.unsuspend=null,n()}}}var ju=null;function qu(n,e){n.stylesheets=null,n.unsuspend!==null&&(n.count++,ju=new Map,e.forEach(L_,n),ju=null,Hu.call(n))}function L_(n,e){if(!(e.state.loading&4)){var t=ju.get(n);if(t)var i=t.get(null);else{t=new Map,ju.set(n,t);for(var s=n.querySelectorAll("link[data-precedence],style[data-precedence]"),o=0;o<s.length;o++){var g=s[o];(g.nodeName==="LINK"||g.getAttribute("media")!=="not all")&&(t.set(g.dataset.precedence,g),i=g)}i&&t.set(null,i)}s=e.instance,g=s.getAttribute("data-precedence"),o=t.get(g)||i,o===i&&t.set(null,s),t.set(g,s),this.count++,i=Hu.bind(this),s.addEventListener("load",i),s.addEventListener("error",i),o?o.parentNode.insertBefore(s,o.nextSibling):(n=n.nodeType===9?n.head:n,n.insertBefore(s,n.firstChild)),e.state.loading|=4}}var ma={$$typeof:q,Provider:null,Consumer:null,_currentValue:sn,_currentValue2:sn,_threadCount:0};function U_(n,e,t,i,s,o,g,v,S){this.tag=1,this.containerInfo=n,this.pingCache=this.current=this.pendingChildren=null,this.timeoutHandle=-1,this.callbackNode=this.next=this.pendingContext=this.context=this.cancelPendingCommit=null,this.callbackPriority=0,this.expirationTimes=pr(-1),this.entangledLanes=this.shellSuspendCounter=this.errorRecoveryDisabledLanes=this.expiredLanes=this.warmLanes=this.pingedLanes=this.suspendedLanes=this.pendingLanes=0,this.entanglements=pr(0),this.hiddenUpdates=pr(null),this.identifierPrefix=i,this.onUncaughtError=s,this.onCaughtError=o,this.onRecoverableError=g,this.pooledCache=null,this.pooledCacheLanes=0,this.formState=S,this.incompleteTransitions=new Map}function fh(n,e,t,i,s,o,g,v,S,N,G,V){return n=new U_(n,e,t,g,S,N,G,V,v),e=1,o===!0&&(e|=24),o=Oe(3,null,null,e),n.current=o,o.stateNode=n,e=Pr(),e.refCount++,n.pooledCache=e,e.refCount++,o.memoizedState={element:i,isDehydrated:t,cache:e},ls(o),n}function mh(n){return n?(n=ql,n):ql}function dh(n,e,t,i,s,o){s=mh(s),i.context===null?i.context=s:i.pendingContext=s,i=Xt(e),i.payload={element:t},o=o===void 0?null:o,o!==null&&(i.callback=o),t=Ht(n,i,e),t!==null&&(Re(t,n,e),Vi(t,n,e))}function hh(n,e){if(n=n.memoizedState,n!==null&&n.dehydrated!==null){var t=n.retryLane;n.retryLane=t!==0&&t<e?t:e}}function xo(n,e){hh(n,e),(n=n.alternate)&&hh(n,e)}function ph(n){if(n.tag===13||n.tag===31){var e=cl(n,67108864);e!==null&&Re(e,n,67108864),xo(n,67108864)}}function gh(n){if(n.tag===13||n.tag===31){var e=Ge();e=gr(e);var t=cl(n,e);t!==null&&Re(t,n,e),xo(n,e)}}var Vu=!0;function B_(n,e,t,i){var s=L.T;L.T=null;var o=Q.p;try{Q.p=2,To(n,e,t,i)}finally{Q.p=o,L.T=s}}function G_(n,e,t,i){var s=L.T;L.T=null;var o=Q.p;try{Q.p=8,To(n,e,t,i)}finally{Q.p=o,L.T=s}}function To(n,e,t,i){if(Vu){var s=So(i);if(s===null)so(n,e,i,Yu,t),_h(n,i);else if(X_(s,n,e,t,i))i.stopPropagation();else if(_h(n,i),e&4&&-1<I_.indexOf(n)){for(;s!==null;){var o=Dl(s);if(o!==null)switch(o.tag){case 3:if(o=o.stateNode,o.current.memoizedState.isDehydrated){var g=al(o.pendingLanes);if(g!==0){var v=o;for(v.pendingLanes|=2,v.entangledLanes|=2;g;){var S=1<<31-Hn(g);v.entanglements[1]|=S,g&=~S}rt(o),(On&6)===0&&(zu=ye()+500,ua(0))}}break;case 31:case 13:v=cl(o,2),v!==null&&Re(v,o,2),wu(),xo(o,2)}if(o=So(i),o===null&&so(n,e,i,Yu,t),o===s)break;s=o}s!==null&&i.stopPropagation()}else so(n,e,i,null,t)}}function So(n){return n=kr(n),ko(n)}var Yu=null;function ko(n){if(Yu=null,n=Nl(n),n!==null){var e=m(n);if(e===null)n=null;else{var t=e.tag;if(t===13){if(n=f(e),n!==null)return n;n=null}else if(t===31){if(n=h(e),n!==null)return n;n=null}else if(t===3){if(e.stateNode.current.memoizedState.isDehydrated)return e.tag===3?e.stateNode.containerInfo:null;n=null}else e!==n&&(n=null)}}return Yu=n,null}function yh(n){switch(n){case"beforetoggle":case"cancel":case"click":case"close":case"contextmenu":case"copy":case"cut":case"auxclick":case"dblclick":case"dragend":case"dragstart":case"drop":case"focusin":case"focusout":case"input":case"invalid":case"keydown":case"keypress":case"keyup":case"mousedown":case"mouseup":case"paste":case"pause":case"play":case"pointercancel":case"pointerdown":case"pointerup":case"ratechange":case"reset":case"resize":case"seeked":case"submit":case"toggle":case"touchcancel":case"touchend":case"touchstart":case"volumechange":case"change":case"selectionchange":case"textInput":case"compositionstart":case"compositionend":case"compositionupdate":case"beforeblur":case"afterblur":case"beforeinput":case"blur":case"fullscreenchange":case"focus":case"hashchange":case"popstate":case"select":case"selectstart":return 2;case"drag":case"dragenter":case"dragexit":case"dragleave":case"dragover":case"mousemove":case"mouseout":case"mouseover":case"pointermove":case"pointerout":case"pointerover":case"scroll":case"touchmove":case"wheel":case"mouseenter":case"mouseleave":case"pointerenter":case"pointerleave":return 8;case"message":switch(hr()){case H:return 2;case $:return 8;case gn:case xn:return 32;case Mn:return 268435456;default:return 32}default:return 32}}var Ao=!1,$t=null,Pt=null,nl=null,da=new Map,ha=new Map,el=[],I_="mousedown mouseup touchcancel touchend touchstart auxclick dblclick pointercancel pointerdown pointerup dragend dragstart drop compositionend compositionstart keydown keypress keyup input textInput copy cut paste click change contextmenu reset".split(" ");function _h(n,e){switch(n){case"focusin":case"focusout":$t=null;break;case"dragenter":case"dragleave":Pt=null;break;case"mouseover":case"mouseout":nl=null;break;case"pointerover":case"pointerout":da.delete(e.pointerId);break;case"gotpointercapture":case"lostpointercapture":ha.delete(e.pointerId)}}function pa(n,e,t,i,s,o){return n===null||n.nativeEvent!==o?(n={blockedOn:e,domEventName:t,eventSystemFlags:i,nativeEvent:o,targetContainers:[s]},e!==null&&(e=Dl(e),e!==null&&ph(e)),n):(n.eventSystemFlags|=i,e=n.targetContainers,s!==null&&e.indexOf(s)===-1&&e.push(s),n)}function X_(n,e,t,i,s){switch(e){case"focusin":return $t=pa($t,n,e,t,i,s),!0;case"dragenter":return Pt=pa(Pt,n,e,t,i,s),!0;case"mouseover":return nl=pa(nl,n,e,t,i,s),!0;case"pointerover":var o=s.pointerId;return da.set(o,pa(da.get(o)||null,n,e,t,i,s)),!0;case"gotpointercapture":return o=s.pointerId,ha.set(o,pa(ha.get(o)||null,n,e,t,i,s)),!0}return!1}function vh(n){var e=Nl(n.target);if(e!==null){var t=m(e);if(t!==null){if(e=t.tag,e===13){if(e=f(t),e!==null){n.blockedOn=e,Dc(n.priority,function(){gh(t)});return}}else if(e===31){if(e=h(t),e!==null){n.blockedOn=e,Dc(n.priority,function(){gh(t)});return}}else if(e===3&&t.stateNode.current.memoizedState.isDehydrated){n.blockedOn=t.tag===3?t.stateNode.containerInfo:null;return}}}n.blockedOn=null}function Qu(n){if(n.blockedOn!==null)return!1;for(var e=n.targetContainers;0<e.length;){var t=So(n.nativeEvent);if(t===null){t=n.nativeEvent;var i=new t.constructor(t.type,t);Sr=i,t.target.dispatchEvent(i),Sr=null}else return e=Dl(t),e!==null&&ph(e),n.blockedOn=t,!1;e.shift()}return!0}function bh(n,e,t){Qu(n)&&t.delete(e)}function H_(){Ao=!1,$t!==null&&Qu($t)&&($t=null),Pt!==null&&Qu(Pt)&&(Pt=null),nl!==null&&Qu(nl)&&(nl=null),da.forEach(bh),ha.forEach(bh)}function Fu(n,e){n.blockedOn===e&&(n.blockedOn=null,Ao||(Ao=!0,l.unstable_scheduleCallback(l.unstable_NormalPriority,H_)))}var Zu=null;function Eh(n){Zu!==n&&(Zu=n,l.unstable_scheduleCallback(l.unstable_NormalPriority,function(){Zu===n&&(Zu=null);for(var e=0;e<n.length;e+=3){var t=n[e],i=n[e+1],s=n[e+2];if(typeof i!="function"){if(ko(i||t)===null)continue;break}var o=Dl(t);o!==null&&(n.splice(e,3),e-=3,Ts(o,{pending:!0,data:s,method:t.method,action:i},i,s))}}))}function di(n){function e(S){return Fu(S,n)}$t!==null&&Fu($t,n),Pt!==null&&Fu(Pt,n),nl!==null&&Fu(nl,n),da.forEach(e),ha.forEach(e);for(var t=0;t<el.length;t++){var i=el[t];i.blockedOn===n&&(i.blockedOn=null)}for(;0<el.length&&(t=el[0],t.blockedOn===null);)vh(t),t.blockedOn===null&&el.shift();if(t=(n.ownerDocument||n).$$reactFormReplay,t!=null)for(i=0;i<t.length;i+=3){var s=t[i],o=t[i+1],g=s[xe]||null;if(typeof o=="function")g||Eh(t);else if(g){var v=null;if(o&&o.hasAttribute("formAction")){if(s=o,g=o[xe]||null)v=g.formAction;else if(ko(s)!==null)continue}else v=g.action;typeof v=="function"?t[i+1]=v:(t.splice(i,3),i-=3),Eh(t)}}}function xh(){function n(o){o.canIntercept&&o.info==="react-transition"&&o.intercept({handler:function(){return new Promise(function(g){return s=g})},focusReset:"manual",scroll:"manual"})}function e(){s!==null&&(s(),s=null),i||setTimeout(t,20)}function t(){if(!i&&!navigation.transition){var o=navigation.currentEntry;o&&o.url!=null&&navigation.navigate(o.url,{state:o.getState(),info:"react-transition",history:"replace"})}}if(typeof navigation=="object"){var i=!1,s=null;return navigation.addEventListener("navigate",n),navigation.addEventListener("navigatesuccess",e),navigation.addEventListener("navigateerror",e),setTimeout(t,100),function(){i=!0,navigation.removeEventListener("navigate",n),navigation.removeEventListener("navigatesuccess",e),navigation.removeEventListener("navigateerror",e),s!==null&&(s(),s=null)}}}function zo(n){this._internalRoot=n}Ku.prototype.render=zo.prototype.render=function(n){var e=this._internalRoot;if(e===null)throw Error(r(409));var t=e.current,i=Ge();dh(t,i,n,e,null,null)},Ku.prototype.unmount=zo.prototype.unmount=function(){var n=this._internalRoot;if(n!==null){this._internalRoot=null;var e=n.containerInfo;dh(n.current,2,null,n,null,null),wu(),e[Cl]=null}};function Ku(n){this._internalRoot=n}Ku.prototype.unstable_scheduleHydration=function(n){if(n){var e=Nc();n={blockedOn:null,target:n,priority:e};for(var t=0;t<el.length&&e!==0&&e<el[t].priority;t++);el.splice(t,0,n),t===0&&vh(n)}};var Th=u.version;if(Th!=="19.2.4")throw Error(r(527,Th,"19.2.4"));Q.findDOMNode=function(n){var e=n._reactInternals;if(e===void 0)throw typeof n.render=="function"?Error(r(188)):(n=Object.keys(n).join(","),Error(r(268,n)));return n=d(e),n=n!==null?_(n):null,n=n===null?null:n.stateNode,n};var j_={bundleType:0,version:"19.2.4",rendererPackageName:"react-dom",currentDispatcherRef:L,reconcilerVersion:"19.2.4"};if(typeof __REACT_DEVTOOLS_GLOBAL_HOOK__<"u"){var Ju=__REACT_DEVTOOLS_GLOBAL_HOOK__;if(!Ju.isDisabled&&Ju.supportsFiber)try{_e=Ju.inject(j_),ie=Ju}catch{}}return ya.createRoot=function(n,e){if(!c(n))throw Error(r(299));var t=!1,i="",s=Cm,o=Nm,g=Dm;return e!=null&&(e.unstable_strictMode===!0&&(t=!0),e.identifierPrefix!==void 0&&(i=e.identifierPrefix),e.onUncaughtError!==void 0&&(s=e.onUncaughtError),e.onCaughtError!==void 0&&(o=e.onCaughtError),e.onRecoverableError!==void 0&&(g=e.onRecoverableError)),e=fh(n,1,!1,null,null,t,i,null,s,o,g,xh),n[Cl]=e.current,ro(n),new zo(e)},ya.hydrateRoot=function(n,e,t){if(!c(n))throw Error(r(299));var i=!1,s="",o=Cm,g=Nm,v=Dm,S=null;return t!=null&&(t.unstable_strictMode===!0&&(i=!0),t.identifierPrefix!==void 0&&(s=t.identifierPrefix),t.onUncaughtError!==void 0&&(o=t.onUncaughtError),t.onCaughtError!==void 0&&(g=t.onCaughtError),t.onRecoverableError!==void 0&&(v=t.onRecoverableError),t.formState!==void 0&&(S=t.formState)),e=fh(n,1,!0,e,t??null,i,s,S,o,g,v,xh),e.context=mh(null),t=e.current,i=Ge(),i=gr(i),s=Xt(i),s.callback=null,Ht(t,s,i),t=i,e.current.lanes=t,Ai(e,t),rt(e),n[Cl]=e.current,ro(n),new Ku(e)},ya.version="19.2.4",ya}var Oh;function P_(){if(Oh)return Co.exports;Oh=1;function l(){if(!(typeof __REACT_DEVTOOLS_GLOBAL_HOOK__>"u"||typeof __REACT_DEVTOOLS_GLOBAL_HOOK__.checkDCE!="function"))try{__REACT_DEVTOOLS_GLOBAL_HOOK__.checkDCE(l)}catch(u){console.error(u)}}return l(),Co.exports=$_(),Co.exports}var n1=P_();const e1=ur(n1);function t1(l,u){const a={};return(l[l.length-1]===""?[...l,""]:l).join((a.padRight?" ":"")+","+(a.padLeft===!1?"":" ")).trim()}const l1=/^[$_\p{ID_Start}][$_\u{200C}\u{200D}\p{ID_Continue}]*$/u,i1=/^[$_\p{ID_Start}][-$_\u{200C}\u{200D}\p{ID_Continue}]*$/u,a1={};function Mh(l,u){return(a1.jsx?i1:l1).test(l)}const u1=/[ \t\n\f\r]/g;function r1(l){return typeof l=="object"?l.type==="text"?Lh(l.value):!1:Lh(l)}function Lh(l){return l.replace(u1,"")===""}class wa{constructor(u,a,r){this.normal=a,this.property=u,r&&(this.space=r)}}wa.prototype.normal={};wa.prototype.property={};wa.prototype.space=void 0;function Ap(l,u){const a={},r={};for(const c of l)Object.assign(a,c.property),Object.assign(r,c.normal);return new wa(a,r,u)}function Wo(l){return l.toLowerCase()}class Ce{constructor(u,a){this.attribute=a,this.property=u}}Ce.prototype.attribute="";Ce.prototype.booleanish=!1;Ce.prototype.boolean=!1;Ce.prototype.commaOrSpaceSeparated=!1;Ce.prototype.commaSeparated=!1;Ce.prototype.defined=!1;Ce.prototype.mustUseProperty=!1;Ce.prototype.number=!1;Ce.prototype.overloadedBoolean=!1;Ce.prototype.property="";Ce.prototype.spaceSeparated=!1;Ce.prototype.space=void 0;let s1=0;const bn=kl(),le=kl(),$o=kl(),Z=kl(),Vn=kl(),vi=kl(),Ie=kl();function kl(){return 2**++s1}const Po=Object.freeze(Object.defineProperty({__proto__:null,boolean:bn,booleanish:le,commaOrSpaceSeparated:Ie,commaSeparated:vi,number:Z,overloadedBoolean:$o,spaceSeparated:Vn},Symbol.toStringTag,{value:"Module"})),Mo=Object.keys(Po);class oc extends Ce{constructor(u,a,r,c){let m=-1;if(super(u,a),Uh(this,"space",c),typeof r=="number")for(;++m<Mo.length;){const f=Mo[m];Uh(this,Mo[m],(r&Po[f])===Po[f])}}}oc.prototype.defined=!0;function Uh(l,u,a){a&&(l[u]=a)}function Ei(l){const u={},a={};for(const[r,c]of Object.entries(l.properties)){const m=new oc(r,l.transform(l.attributes||{},r),c,l.space);l.mustUseProperty&&l.mustUseProperty.includes(r)&&(m.mustUseProperty=!0),u[r]=m,a[Wo(r)]=r,a[Wo(m.attribute)]=r}return new wa(u,a,l.space)}const zp=Ei({properties:{ariaActiveDescendant:null,ariaAtomic:le,ariaAutoComplete:null,ariaBusy:le,ariaChecked:le,ariaColCount:Z,ariaColIndex:Z,ariaColSpan:Z,ariaControls:Vn,ariaCurrent:null,ariaDescribedBy:Vn,ariaDetails:null,ariaDisabled:le,ariaDropEffect:Vn,ariaErrorMessage:null,ariaExpanded:le,ariaFlowTo:Vn,ariaGrabbed:le,ariaHasPopup:null,ariaHidden:le,ariaInvalid:null,ariaKeyShortcuts:null,ariaLabel:null,ariaLabelledBy:Vn,ariaLevel:Z,ariaLive:null,ariaModal:le,ariaMultiLine:le,ariaMultiSelectable:le,ariaOrientation:null,ariaOwns:Vn,ariaPlaceholder:null,ariaPosInSet:Z,ariaPressed:le,ariaReadOnly:le,ariaRelevant:null,ariaRequired:le,ariaRoleDescription:Vn,ariaRowCount:Z,ariaRowIndex:Z,ariaRowSpan:Z,ariaSelected:le,ariaSetSize:Z,ariaSort:null,ariaValueMax:Z,ariaValueMin:Z,ariaValueNow:Z,ariaValueText:null,role:null},transform(l,u){return u==="role"?u:"aria-"+u.slice(4).toLowerCase()}});function Rp(l,u){return u in l?l[u]:u}function wp(l,u){return Rp(l,u.toLowerCase())}const o1=Ei({attributes:{acceptcharset:"accept-charset",classname:"class",htmlfor:"for",httpequiv:"http-equiv"},mustUseProperty:["checked","multiple","muted","selected"],properties:{abbr:null,accept:vi,acceptCharset:Vn,accessKey:Vn,action:null,allow:null,allowFullScreen:bn,allowPaymentRequest:bn,allowUserMedia:bn,alt:null,as:null,async:bn,autoCapitalize:null,autoComplete:Vn,autoFocus:bn,autoPlay:bn,blocking:Vn,capture:null,charSet:null,checked:bn,cite:null,className:Vn,cols:Z,colSpan:null,content:null,contentEditable:le,controls:bn,controlsList:Vn,coords:Z|vi,crossOrigin:null,data:null,dateTime:null,decoding:null,default:bn,defer:bn,dir:null,dirName:null,disabled:bn,download:$o,draggable:le,encType:null,enterKeyHint:null,fetchPriority:null,form:null,formAction:null,formEncType:null,formMethod:null,formNoValidate:bn,formTarget:null,headers:Vn,height:Z,hidden:$o,high:Z,href:null,hrefLang:null,htmlFor:Vn,httpEquiv:Vn,id:null,imageSizes:null,imageSrcSet:null,inert:bn,inputMode:null,integrity:null,is:null,isMap:bn,itemId:null,itemProp:Vn,itemRef:Vn,itemScope:bn,itemType:Vn,kind:null,label:null,lang:null,language:null,list:null,loading:null,loop:bn,low:Z,manifest:null,max:null,maxLength:Z,media:null,method:null,min:null,minLength:Z,multiple:bn,muted:bn,name:null,nonce:null,noModule:bn,noValidate:bn,onAbort:null,onAfterPrint:null,onAuxClick:null,onBeforeMatch:null,onBeforePrint:null,onBeforeToggle:null,onBeforeUnload:null,onBlur:null,onCancel:null,onCanPlay:null,onCanPlayThrough:null,onChange:null,onClick:null,onClose:null,onContextLost:null,onContextMenu:null,onContextRestored:null,onCopy:null,onCueChange:null,onCut:null,onDblClick:null,onDrag:null,onDragEnd:null,onDragEnter:null,onDragExit:null,onDragLeave:null,onDragOver:null,onDragStart:null,onDrop:null,onDurationChange:null,onEmptied:null,onEnded:null,onError:null,onFocus:null,onFormData:null,onHashChange:null,onInput:null,onInvalid:null,onKeyDown:null,onKeyPress:null,onKeyUp:null,onLanguageChange:null,onLoad:null,onLoadedData:null,onLoadedMetadata:null,onLoadEnd:null,onLoadStart:null,onMessage:null,onMessageError:null,onMouseDown:null,onMouseEnter:null,onMouseLeave:null,onMouseMove:null,onMouseOut:null,onMouseOver:null,onMouseUp:null,onOffline:null,onOnline:null,onPageHide:null,onPageShow:null,onPaste:null,onPause:null,onPlay:null,onPlaying:null,onPopState:null,onProgress:null,onRateChange:null,onRejectionHandled:null,onReset:null,onResize:null,onScroll:null,onScrollEnd:null,onSecurityPolicyViolation:null,onSeeked:null,onSeeking:null,onSelect:null,onSlotChange:null,onStalled:null,onStorage:null,onSubmit:null,onSuspend:null,onTimeUpdate:null,onToggle:null,onUnhandledRejection:null,onUnload:null,onVolumeChange:null,onWaiting:null,onWheel:null,open:bn,optimum:Z,pattern:null,ping:Vn,placeholder:null,playsInline:bn,popover:null,popoverTarget:null,popoverTargetAction:null,poster:null,preload:null,readOnly:bn,referrerPolicy:null,rel:Vn,required:bn,reversed:bn,rows:Z,rowSpan:Z,sandbox:Vn,scope:null,scoped:bn,seamless:bn,selected:bn,shadowRootClonable:bn,shadowRootDelegatesFocus:bn,shadowRootMode:null,shape:null,size:Z,sizes:null,slot:null,span:Z,spellCheck:le,src:null,srcDoc:null,srcLang:null,srcSet:null,start:Z,step:null,style:null,tabIndex:Z,target:null,title:null,translate:null,type:null,typeMustMatch:bn,useMap:null,value:le,width:Z,wrap:null,writingSuggestions:null,align:null,aLink:null,archive:Vn,axis:null,background:null,bgColor:null,border:Z,borderColor:null,bottomMargin:Z,cellPadding:null,cellSpacing:null,char:null,charOff:null,classId:null,clear:null,code:null,codeBase:null,codeType:null,color:null,compact:bn,declare:bn,event:null,face:null,frame:null,frameBorder:null,hSpace:Z,leftMargin:Z,link:null,longDesc:null,lowSrc:null,marginHeight:Z,marginWidth:Z,noResize:bn,noHref:bn,noShade:bn,noWrap:bn,object:null,profile:null,prompt:null,rev:null,rightMargin:Z,rules:null,scheme:null,scrolling:le,standby:null,summary:null,text:null,topMargin:Z,valueType:null,version:null,vAlign:null,vLink:null,vSpace:Z,allowTransparency:null,autoCorrect:null,autoSave:null,disablePictureInPicture:bn,disableRemotePlayback:bn,prefix:null,property:null,results:Z,security:null,unselectable:null},space:"html",transform:wp}),c1=Ei({attributes:{accentHeight:"accent-height",alignmentBaseline:"alignment-baseline",arabicForm:"arabic-form",baselineShift:"baseline-shift",capHeight:"cap-height",className:"class",clipPath:"clip-path",clipRule:"clip-rule",colorInterpolation:"color-interpolation",colorInterpolationFilters:"color-interpolation-filters",colorProfile:"color-profile",colorRendering:"color-rendering",crossOrigin:"crossorigin",dataType:"datatype",dominantBaseline:"dominant-baseline",enableBackground:"enable-background",fillOpacity:"fill-opacity",fillRule:"fill-rule",floodColor:"flood-color",floodOpacity:"flood-opacity",fontFamily:"font-family",fontSize:"font-size",fontSizeAdjust:"font-size-adjust",fontStretch:"font-stretch",fontStyle:"font-style",fontVariant:"font-variant",fontWeight:"font-weight",glyphName:"glyph-name",glyphOrientationHorizontal:"glyph-orientation-horizontal",glyphOrientationVertical:"glyph-orientation-vertical",hrefLang:"hreflang",horizAdvX:"horiz-adv-x",horizOriginX:"horiz-origin-x",horizOriginY:"horiz-origin-y",imageRendering:"image-rendering",letterSpacing:"letter-spacing",lightingColor:"lighting-color",markerEnd:"marker-end",markerMid:"marker-mid",markerStart:"marker-start",navDown:"nav-down",navDownLeft:"nav-down-left",navDownRight:"nav-down-right",navLeft:"nav-left",navNext:"nav-next",navPrev:"nav-prev",navRight:"nav-right",navUp:"nav-up",navUpLeft:"nav-up-left",navUpRight:"nav-up-right",onAbort:"onabort",onActivate:"onactivate",onAfterPrint:"onafterprint",onBeforePrint:"onbeforeprint",onBegin:"onbegin",onCancel:"oncancel",onCanPlay:"oncanplay",onCanPlayThrough:"oncanplaythrough",onChange:"onchange",onClick:"onclick",onClose:"onclose",onCopy:"oncopy",onCueChange:"oncuechange",onCut:"oncut",onDblClick:"ondblclick",onDrag:"ondrag",onDragEnd:"ondragend",onDragEnter:"ondragenter",onDragExit:"ondragexit",onDragLeave:"ondragleave",onDragOver:"ondragover",onDragStart:"ondragstart",onDrop:"ondrop",onDurationChange:"ondurationchange",onEmptied:"onemptied",onEnd:"onend",onEnded:"onended",onError:"onerror",onFocus:"onfocus",onFocusIn:"onfocusin",onFocusOut:"onfocusout",onHashChange:"onhashchange",onInput:"oninput",onInvalid:"oninvalid",onKeyDown:"onkeydown",onKeyPress:"onkeypress",onKeyUp:"onkeyup",onLoad:"onload",onLoadedData:"onloadeddata",onLoadedMetadata:"onloadedmetadata",onLoadStart:"onloadstart",onMessage:"onmessage",onMouseDown:"onmousedown",onMouseEnter:"onmouseenter",onMouseLeave:"onmouseleave",onMouseMove:"onmousemove",onMouseOut:"onmouseout",onMouseOver:"onmouseover",onMouseUp:"onmouseup",onMouseWheel:"onmousewheel",onOffline:"onoffline",onOnline:"ononline",onPageHide:"onpagehide",onPageShow:"onpageshow",onPaste:"onpaste",onPause:"onpause",onPlay:"onplay",onPlaying:"onplaying",onPopState:"onpopstate",onProgress:"onprogress",onRateChange:"onratechange",onRepeat:"onrepeat",onReset:"onreset",onResize:"onresize",onScroll:"onscroll",onSeeked:"onseeked",onSeeking:"onseeking",onSelect:"onselect",onShow:"onshow",onStalled:"onstalled",onStorage:"onstorage",onSubmit:"onsubmit",onSuspend:"onsuspend",onTimeUpdate:"ontimeupdate",onToggle:"ontoggle",onUnload:"onunload",onVolumeChange:"onvolumechange",onWaiting:"onwaiting",onZoom:"onzoom",overlinePosition:"overline-position",overlineThickness:"overline-thickness",paintOrder:"paint-order",panose1:"panose-1",pointerEvents:"pointer-events",referrerPolicy:"referrerpolicy",renderingIntent:"rendering-intent",shapeRendering:"shape-rendering",stopColor:"stop-color",stopOpacity:"stop-opacity",strikethroughPosition:"strikethrough-position",strikethroughThickness:"strikethrough-thickness",strokeDashArray:"stroke-dasharray",strokeDashOffset:"stroke-dashoffset",strokeLineCap:"stroke-linecap",strokeLineJoin:"stroke-linejoin",strokeMiterLimit:"stroke-miterlimit",strokeOpacity:"stroke-opacity",strokeWidth:"stroke-width",tabIndex:"tabindex",textAnchor:"text-anchor",textDecoration:"text-decoration",textRendering:"text-rendering",transformOrigin:"transform-origin",typeOf:"typeof",underlinePosition:"underline-position",underlineThickness:"underline-thickness",unicodeBidi:"unicode-bidi",unicodeRange:"unicode-range",unitsPerEm:"units-per-em",vAlphabetic:"v-alphabetic",vHanging:"v-hanging",vIdeographic:"v-ideographic",vMathematical:"v-mathematical",vectorEffect:"vector-effect",vertAdvY:"vert-adv-y",vertOriginX:"vert-origin-x",vertOriginY:"vert-origin-y",wordSpacing:"word-spacing",writingMode:"writing-mode",xHeight:"x-height",playbackOrder:"playbackorder",timelineBegin:"timelinebegin"},properties:{about:Ie,accentHeight:Z,accumulate:null,additive:null,alignmentBaseline:null,alphabetic:Z,amplitude:Z,arabicForm:null,ascent:Z,attributeName:null,attributeType:null,azimuth:Z,bandwidth:null,baselineShift:null,baseFrequency:null,baseProfile:null,bbox:null,begin:null,bias:Z,by:null,calcMode:null,capHeight:Z,className:Vn,clip:null,clipPath:null,clipPathUnits:null,clipRule:null,color:null,colorInterpolation:null,colorInterpolationFilters:null,colorProfile:null,colorRendering:null,content:null,contentScriptType:null,contentStyleType:null,crossOrigin:null,cursor:null,cx:null,cy:null,d:null,dataType:null,defaultAction:null,descent:Z,diffuseConstant:Z,direction:null,display:null,dur:null,divisor:Z,dominantBaseline:null,download:bn,dx:null,dy:null,edgeMode:null,editable:null,elevation:Z,enableBackground:null,end:null,event:null,exponent:Z,externalResourcesRequired:null,fill:null,fillOpacity:Z,fillRule:null,filter:null,filterRes:null,filterUnits:null,floodColor:null,floodOpacity:null,focusable:null,focusHighlight:null,fontFamily:null,fontSize:null,fontSizeAdjust:null,fontStretch:null,fontStyle:null,fontVariant:null,fontWeight:null,format:null,fr:null,from:null,fx:null,fy:null,g1:vi,g2:vi,glyphName:vi,glyphOrientationHorizontal:null,glyphOrientationVertical:null,glyphRef:null,gradientTransform:null,gradientUnits:null,handler:null,hanging:Z,hatchContentUnits:null,hatchUnits:null,height:null,href:null,hrefLang:null,horizAdvX:Z,horizOriginX:Z,horizOriginY:Z,id:null,ideographic:Z,imageRendering:null,initialVisibility:null,in:null,in2:null,intercept:Z,k:Z,k1:Z,k2:Z,k3:Z,k4:Z,kernelMatrix:Ie,kernelUnitLength:null,keyPoints:null,keySplines:null,keyTimes:null,kerning:null,lang:null,lengthAdjust:null,letterSpacing:null,lightingColor:null,limitingConeAngle:Z,local:null,markerEnd:null,markerMid:null,markerStart:null,markerHeight:null,markerUnits:null,markerWidth:null,mask:null,maskContentUnits:null,maskUnits:null,mathematical:null,max:null,media:null,mediaCharacterEncoding:null,mediaContentEncodings:null,mediaSize:Z,mediaTime:null,method:null,min:null,mode:null,name:null,navDown:null,navDownLeft:null,navDownRight:null,navLeft:null,navNext:null,navPrev:null,navRight:null,navUp:null,navUpLeft:null,navUpRight:null,numOctaves:null,observer:null,offset:null,onAbort:null,onActivate:null,onAfterPrint:null,onBeforePrint:null,onBegin:null,onCancel:null,onCanPlay:null,onCanPlayThrough:null,onChange:null,onClick:null,onClose:null,onCopy:null,onCueChange:null,onCut:null,onDblClick:null,onDrag:null,onDragEnd:null,onDragEnter:null,onDragExit:null,onDragLeave:null,onDragOver:null,onDragStart:null,onDrop:null,onDurationChange:null,onEmptied:null,onEnd:null,onEnded:null,onError:null,onFocus:null,onFocusIn:null,onFocusOut:null,onHashChange:null,onInput:null,onInvalid:null,onKeyDown:null,onKeyPress:null,onKeyUp:null,onLoad:null,onLoadedData:null,onLoadedMetadata:null,onLoadStart:null,onMessage:null,onMouseDown:null,onMouseEnter:null,onMouseLeave:null,onMouseMove:null,onMouseOut:null,onMouseOver:null,onMouseUp:null,onMouseWheel:null,onOffline:null,onOnline:null,onPageHide:null,onPageShow:null,onPaste:null,onPause:null,onPlay:null,onPlaying:null,onPopState:null,onProgress:null,onRateChange:null,onRepeat:null,onReset:null,onResize:null,onScroll:null,onSeeked:null,onSeeking:null,onSelect:null,onShow:null,onStalled:null,onStorage:null,onSubmit:null,onSuspend:null,onTimeUpdate:null,onToggle:null,onUnload:null,onVolumeChange:null,onWaiting:null,onZoom:null,opacity:null,operator:null,order:null,orient:null,orientation:null,origin:null,overflow:null,overlay:null,overlinePosition:Z,overlineThickness:Z,paintOrder:null,panose1:null,path:null,pathLength:Z,patternContentUnits:null,patternTransform:null,patternUnits:null,phase:null,ping:Vn,pitch:null,playbackOrder:null,pointerEvents:null,points:null,pointsAtX:Z,pointsAtY:Z,pointsAtZ:Z,preserveAlpha:null,preserveAspectRatio:null,primitiveUnits:null,propagate:null,property:Ie,r:null,radius:null,referrerPolicy:null,refX:null,refY:null,rel:Ie,rev:Ie,renderingIntent:null,repeatCount:null,repeatDur:null,requiredExtensions:Ie,requiredFeatures:Ie,requiredFonts:Ie,requiredFormats:Ie,resource:null,restart:null,result:null,rotate:null,rx:null,ry:null,scale:null,seed:null,shapeRendering:null,side:null,slope:null,snapshotTime:null,specularConstant:Z,specularExponent:Z,spreadMethod:null,spacing:null,startOffset:null,stdDeviation:null,stemh:null,stemv:null,stitchTiles:null,stopColor:null,stopOpacity:null,strikethroughPosition:Z,strikethroughThickness:Z,string:null,stroke:null,strokeDashArray:Ie,strokeDashOffset:null,strokeLineCap:null,strokeLineJoin:null,strokeMiterLimit:Z,strokeOpacity:Z,strokeWidth:null,style:null,surfaceScale:Z,syncBehavior:null,syncBehaviorDefault:null,syncMaster:null,syncTolerance:null,syncToleranceDefault:null,systemLanguage:Ie,tabIndex:Z,tableValues:null,target:null,targetX:Z,targetY:Z,textAnchor:null,textDecoration:null,textRendering:null,textLength:null,timelineBegin:null,title:null,transformBehavior:null,type:null,typeOf:Ie,to:null,transform:null,transformOrigin:null,u1:null,u2:null,underlinePosition:Z,underlineThickness:Z,unicode:null,unicodeBidi:null,unicodeRange:null,unitsPerEm:Z,values:null,vAlphabetic:Z,vMathematical:Z,vectorEffect:null,vHanging:Z,vIdeographic:Z,version:null,vertAdvY:Z,vertOriginX:Z,vertOriginY:Z,viewBox:null,viewTarget:null,visibility:null,width:null,widths:null,wordSpacing:null,writingMode:null,x:null,x1:null,x2:null,xChannelSelector:null,xHeight:Z,y:null,y1:null,y2:null,yChannelSelector:null,z:null,zoomAndPan:null},space:"svg",transform:Rp}),Cp=Ei({properties:{xLinkActuate:null,xLinkArcRole:null,xLinkHref:null,xLinkRole:null,xLinkShow:null,xLinkTitle:null,xLinkType:null},space:"xlink",transform(l,u){return"xlink:"+u.slice(5).toLowerCase()}}),Np=Ei({attributes:{xmlnsxlink:"xmlns:xlink"},properties:{xmlnsXLink:null,xmlns:null},space:"xmlns",transform:wp}),Dp=Ei({properties:{xmlBase:null,xmlLang:null,xmlSpace:null},space:"xml",transform(l,u){return"xml:"+u.slice(3).toLowerCase()}}),f1={classId:"classID",dataType:"datatype",itemId:"itemID",strokeDashArray:"strokeDasharray",strokeDashOffset:"strokeDashoffset",strokeLineCap:"strokeLinecap",strokeLineJoin:"strokeLinejoin",strokeMiterLimit:"strokeMiterlimit",typeOf:"typeof",xLinkActuate:"xlinkActuate",xLinkArcRole:"xlinkArcrole",xLinkHref:"xlinkHref",xLinkRole:"xlinkRole",xLinkShow:"xlinkShow",xLinkTitle:"xlinkTitle",xLinkType:"xlinkType",xmlnsXLink:"xmlnsXlink"},m1=/[A-Z]/g,Bh=/-[a-z]/g,d1=/^data[-\w.:]+$/i;function h1(l,u){const a=Wo(u);let r=u,c=Ce;if(a in l.normal)return l.property[l.normal[a]];if(a.length>4&&a.slice(0,4)==="data"&&d1.test(u)){if(u.charAt(4)==="-"){const m=u.slice(5).replace(Bh,g1);r="data"+m.charAt(0).toUpperCase()+m.slice(1)}else{const m=u.slice(4);if(!Bh.test(m)){let f=m.replace(m1,p1);f.charAt(0)!=="-"&&(f="-"+f),u="data"+f}}c=oc}return new c(r,u)}function p1(l){return"-"+l.toLowerCase()}function g1(l){return l.charAt(1).toUpperCase()}const y1=Ap([zp,o1,Cp,Np,Dp],"html"),cc=Ap([zp,c1,Cp,Np,Dp],"svg");function _1(l){return l.join(" ").trim()}var hi={},Lo,Gh;function v1(){if(Gh)return Lo;Gh=1;var l=/\/\*[^*]*\*+([^/*][^*]*\*+)*\//g,u=/\n/g,a=/^\s*/,r=/^(\*?[-#/*\\\w]+(\[[0-9a-z_-]+\])?)\s*/,c=/^:\s*/,m=/^((?:'(?:\\'|.)*?'|"(?:\\"|.)*?"|\([^)]*?\)|[^};])+)/,f=/^[;\s]*/,h=/^\s+|\s+$/g,p=`
`,d="/",_="*",y="",E="comment",b="declaration";function z(Y,O){if(typeof Y!="string")throw new TypeError("First argument must be a string");if(!Y)return[];O=O||{};var F=1,q=1;function on(ln){var W=ln.match(u);W&&(F+=W.length);var L=ln.lastIndexOf(p);q=~L?ln.length-L:q+ln.length}function mn(){var ln={line:F,column:q};return function(W){return W.position=new B(ln),tn(),W}}function B(ln){this.start=ln,this.end={line:F,column:q},this.source=O.source}B.prototype.content=Y;function D(ln){var W=new Error(O.source+":"+F+":"+q+": "+ln);if(W.reason=ln,W.filename=O.source,W.line=F,W.column=q,W.source=Y,!O.silent)throw W}function K(ln){var W=ln.exec(Y);if(W){var L=W[0];return on(L),Y=Y.slice(L.length),W}}function tn(){K(a)}function w(ln){var W;for(ln=ln||[];W=nn();)W!==!1&&ln.push(W);return ln}function nn(){var ln=mn();if(!(d!=Y.charAt(0)||_!=Y.charAt(1))){for(var W=2;y!=Y.charAt(W)&&(_!=Y.charAt(W)||d!=Y.charAt(W+1));)++W;if(W+=2,y===Y.charAt(W-1))return D("End of comment missing");var L=Y.slice(2,W-2);return q+=2,on(L),Y=Y.slice(W),q+=2,ln({type:E,comment:L})}}function P(){var ln=mn(),W=K(r);if(W){if(nn(),!K(c))return D("property missing ':'");var L=K(m),Q=ln({type:b,property:I(W[0].replace(l,y)),value:L?I(L[0].replace(l,y)):y});return K(f),Q}}function un(){var ln=[];w(ln);for(var W;W=P();)W!==!1&&(ln.push(W),w(ln));return ln}return tn(),un()}function I(Y){return Y?Y.replace(h,y):y}return Lo=z,Lo}var Ih;function b1(){if(Ih)return hi;Ih=1;var l=hi&&hi.__importDefault||function(r){return r&&r.__esModule?r:{default:r}};Object.defineProperty(hi,"__esModule",{value:!0}),hi.default=a;const u=l(v1());function a(r,c){let m=null;if(!r||typeof r!="string")return m;const f=(0,u.default)(r),h=typeof c=="function";return f.forEach(p=>{if(p.type!=="declaration")return;const{property:d,value:_}=p;h?c(d,_,p):_&&(m=m||{},m[d]=_)}),m}return hi}var _a={},Xh;function E1(){if(Xh)return _a;Xh=1,Object.defineProperty(_a,"__esModule",{value:!0}),_a.camelCase=void 0;var l=/^--[a-zA-Z0-9_-]+$/,u=/-([a-z])/g,a=/^[^-]+$/,r=/^-(webkit|moz|ms|o|khtml)-/,c=/^-(ms)-/,m=function(d){return!d||a.test(d)||l.test(d)},f=function(d,_){return _.toUpperCase()},h=function(d,_){return"".concat(_,"-")},p=function(d,_){return _===void 0&&(_={}),m(d)?d:(d=d.toLowerCase(),_.reactCompat?d=d.replace(c,h):d=d.replace(r,h),d.replace(u,f))};return _a.camelCase=p,_a}var va,Hh;function x1(){if(Hh)return va;Hh=1;var l=va&&va.__importDefault||function(c){return c&&c.__esModule?c:{default:c}},u=l(b1()),a=E1();function r(c,m){var f={};return!c||typeof c!="string"||(0,u.default)(c,function(h,p){h&&p&&(f[(0,a.camelCase)(h,m)]=p)}),f}return r.default=r,va=r,va}var T1=x1();const S1=ur(T1),Op=Mp("end"),fc=Mp("start");function Mp(l){return u;function u(a){const r=a&&a.position&&a.position[l]||{};if(typeof r.line=="number"&&r.line>0&&typeof r.column=="number"&&r.column>0)return{line:r.line,column:r.column,offset:typeof r.offset=="number"&&r.offset>-1?r.offset:void 0}}}function k1(l){const u=fc(l),a=Op(l);if(u&&a)return{start:u,end:a}}function Sa(l){return!l||typeof l!="object"?"":"position"in l||"type"in l?jh(l.position):"start"in l||"end"in l?jh(l):"line"in l||"column"in l?nc(l):""}function nc(l){return qh(l&&l.line)+":"+qh(l&&l.column)}function jh(l){return nc(l&&l.start)+"-"+nc(l&&l.end)}function qh(l){return l&&typeof l=="number"?l:1}class ge extends Error{constructor(u,a,r){super(),typeof a=="string"&&(r=a,a=void 0);let c="",m={},f=!1;if(a&&("line"in a&&"column"in a?m={place:a}:"start"in a&&"end"in a?m={place:a}:"type"in a?m={ancestors:[a],place:a.position}:m={...a}),typeof u=="string"?c=u:!m.cause&&u&&(f=!0,c=u.message,m.cause=u),!m.ruleId&&!m.source&&typeof r=="string"){const p=r.indexOf(":");p===-1?m.ruleId=r:(m.source=r.slice(0,p),m.ruleId=r.slice(p+1))}if(!m.place&&m.ancestors&&m.ancestors){const p=m.ancestors[m.ancestors.length-1];p&&(m.place=p.position)}const h=m.place&&"start"in m.place?m.place.start:m.place;this.ancestors=m.ancestors||void 0,this.cause=m.cause||void 0,this.column=h?h.column:void 0,this.fatal=void 0,this.file="",this.message=c,this.line=h?h.line:void 0,this.name=Sa(m.place)||"1:1",this.place=m.place||void 0,this.reason=this.message,this.ruleId=m.ruleId||void 0,this.source=m.source||void 0,this.stack=f&&m.cause&&typeof m.cause.stack=="string"?m.cause.stack:"",this.actual=void 0,this.expected=void 0,this.note=void 0,this.url=void 0}}ge.prototype.file="";ge.prototype.name="";ge.prototype.reason="";ge.prototype.message="";ge.prototype.stack="";ge.prototype.column=void 0;ge.prototype.line=void 0;ge.prototype.ancestors=void 0;ge.prototype.cause=void 0;ge.prototype.fatal=void 0;ge.prototype.place=void 0;ge.prototype.ruleId=void 0;ge.prototype.source=void 0;const mc={}.hasOwnProperty,A1=new Map,z1=/[A-Z]/g,R1=new Set(["table","tbody","thead","tfoot","tr"]),w1=new Set(["td","th"]),Lp="https://github.com/syntax-tree/hast-util-to-jsx-runtime";function C1(l,u){if(!u||u.Fragment===void 0)throw new TypeError("Expected `Fragment` in options");const a=u.filePath||void 0;let r;if(u.development){if(typeof u.jsxDEV!="function")throw new TypeError("Expected `jsxDEV` in options when `development: true`");r=G1(a,u.jsxDEV)}else{if(typeof u.jsx!="function")throw new TypeError("Expected `jsx` in production options");if(typeof u.jsxs!="function")throw new TypeError("Expected `jsxs` in production options");r=B1(a,u.jsx,u.jsxs)}const c={Fragment:u.Fragment,ancestors:[],components:u.components||{},create:r,elementAttributeNameCase:u.elementAttributeNameCase||"react",evaluater:u.createEvaluater?u.createEvaluater():void 0,filePath:a,ignoreInvalidStyle:u.ignoreInvalidStyle||!1,passKeys:u.passKeys!==!1,passNode:u.passNode||!1,schema:u.space==="svg"?cc:y1,stylePropertyNameCase:u.stylePropertyNameCase||"dom",tableCellAlignToStyle:u.tableCellAlignToStyle!==!1},m=Up(c,l,void 0);return m&&typeof m!="string"?m:c.create(l,c.Fragment,{children:m||void 0},void 0)}function Up(l,u,a){if(u.type==="element")return N1(l,u,a);if(u.type==="mdxFlowExpression"||u.type==="mdxTextExpression")return D1(l,u);if(u.type==="mdxJsxFlowElement"||u.type==="mdxJsxTextElement")return M1(l,u,a);if(u.type==="mdxjsEsm")return O1(l,u);if(u.type==="root")return L1(l,u,a);if(u.type==="text")return U1(l,u)}function N1(l,u,a){const r=l.schema;let c=r;u.tagName.toLowerCase()==="svg"&&r.space==="html"&&(c=cc,l.schema=c),l.ancestors.push(u);const m=Gp(l,u.tagName,!1),f=I1(l,u);let h=hc(l,u);return R1.has(u.tagName)&&(h=h.filter(function(p){return typeof p=="string"?!r1(p):!0})),Bp(l,f,m,u),dc(f,h),l.ancestors.pop(),l.schema=r,l.create(u,m,f,a)}function D1(l,u){if(u.data&&u.data.estree&&l.evaluater){const r=u.data.estree.body[0];return r.type,l.evaluater.evaluateExpression(r.expression)}za(l,u.position)}function O1(l,u){if(u.data&&u.data.estree&&l.evaluater)return l.evaluater.evaluateProgram(u.data.estree);za(l,u.position)}function M1(l,u,a){const r=l.schema;let c=r;u.name==="svg"&&r.space==="html"&&(c=cc,l.schema=c),l.ancestors.push(u);const m=u.name===null?l.Fragment:Gp(l,u.name,!0),f=X1(l,u),h=hc(l,u);return Bp(l,f,m,u),dc(f,h),l.ancestors.pop(),l.schema=r,l.create(u,m,f,a)}function L1(l,u,a){const r={};return dc(r,hc(l,u)),l.create(u,l.Fragment,r,a)}function U1(l,u){return u.value}function Bp(l,u,a,r){typeof a!="string"&&a!==l.Fragment&&l.passNode&&(u.node=r)}function dc(l,u){if(u.length>0){const a=u.length>1?u:u[0];a&&(l.children=a)}}function B1(l,u,a){return r;function r(c,m,f,h){const d=Array.isArray(f.children)?a:u;return h?d(m,f,h):d(m,f)}}function G1(l,u){return a;function a(r,c,m,f){const h=Array.isArray(m.children),p=fc(r);return u(c,m,f,h,{columnNumber:p?p.column-1:void 0,fileName:l,lineNumber:p?p.line:void 0},void 0)}}function I1(l,u){const a={};let r,c;for(c in u.properties)if(c!=="children"&&mc.call(u.properties,c)){const m=H1(l,c,u.properties[c]);if(m){const[f,h]=m;l.tableCellAlignToStyle&&f==="align"&&typeof h=="string"&&w1.has(u.tagName)?r=h:a[f]=h}}if(r){const m=a.style||(a.style={});m[l.stylePropertyNameCase==="css"?"text-align":"textAlign"]=r}return a}function X1(l,u){const a={};for(const r of u.attributes)if(r.type==="mdxJsxExpressionAttribute")if(r.data&&r.data.estree&&l.evaluater){const m=r.data.estree.body[0];m.type;const f=m.expression;f.type;const h=f.properties[0];h.type,Object.assign(a,l.evaluater.evaluateExpression(h.argument))}else za(l,u.position);else{const c=r.name;let m;if(r.value&&typeof r.value=="object")if(r.value.data&&r.value.data.estree&&l.evaluater){const h=r.value.data.estree.body[0];h.type,m=l.evaluater.evaluateExpression(h.expression)}else za(l,u.position);else m=r.value===null?!0:r.value;a[c]=m}return a}function hc(l,u){const a=[];let r=-1;const c=l.passKeys?new Map:A1;for(;++r<u.children.length;){const m=u.children[r];let f;if(l.passKeys){const p=m.type==="element"?m.tagName:m.type==="mdxJsxFlowElement"||m.type==="mdxJsxTextElement"?m.name:void 0;if(p){const d=c.get(p)||0;f=p+"-"+d,c.set(p,d+1)}}const h=Up(l,m,f);h!==void 0&&a.push(h)}return a}function H1(l,u,a){const r=h1(l.schema,u);if(!(a==null||typeof a=="number"&&Number.isNaN(a))){if(Array.isArray(a)&&(a=r.commaSeparated?t1(a):_1(a)),r.property==="style"){let c=typeof a=="object"?a:j1(l,String(a));return l.stylePropertyNameCase==="css"&&(c=q1(c)),["style",c]}return[l.elementAttributeNameCase==="react"&&r.space?f1[r.property]||r.property:r.attribute,a]}}function j1(l,u){try{return S1(u,{reactCompat:!0})}catch(a){if(l.ignoreInvalidStyle)return{};const r=a,c=new ge("Cannot parse `style` attribute",{ancestors:l.ancestors,cause:r,ruleId:"style",source:"hast-util-to-jsx-runtime"});throw c.file=l.filePath||void 0,c.url=Lp+"#cannot-parse-style-attribute",c}}function Gp(l,u,a){let r;if(!a)r={type:"Literal",value:u};else if(u.includes(".")){const c=u.split(".");let m=-1,f;for(;++m<c.length;){const h=Mh(c[m])?{type:"Identifier",name:c[m]}:{type:"Literal",value:c[m]};f=f?{type:"MemberExpression",object:f,property:h,computed:!!(m&&h.type==="Literal"),optional:!1}:h}r=f}else r=Mh(u)&&!/^[a-z]/.test(u)?{type:"Identifier",name:u}:{type:"Literal",value:u};if(r.type==="Literal"){const c=r.value;return mc.call(l.components,c)?l.components[c]:c}if(l.evaluater)return l.evaluater.evaluateExpression(r);za(l)}function za(l,u){const a=new ge("Cannot handle MDX estrees without `createEvaluater`",{ancestors:l.ancestors,place:u,ruleId:"mdx-estree",source:"hast-util-to-jsx-runtime"});throw a.file=l.filePath||void 0,a.url=Lp+"#cannot-handle-mdx-estrees-without-createevaluater",a}function q1(l){const u={};let a;for(a in l)mc.call(l,a)&&(u[V1(a)]=l[a]);return u}function V1(l){let u=l.replace(z1,Y1);return u.slice(0,3)==="ms-"&&(u="-"+u),u}function Y1(l){return"-"+l.toLowerCase()}const Uo={action:["form"],cite:["blockquote","del","ins","q"],data:["object"],formAction:["button","input"],href:["a","area","base","link"],icon:["menuitem"],itemId:null,manifest:["html"],ping:["a","area"],poster:["video"],src:["audio","embed","iframe","img","input","script","source","track","video"]},Q1={};function pc(l,u){const a=Q1,r=typeof a.includeImageAlt=="boolean"?a.includeImageAlt:!0,c=typeof a.includeHtml=="boolean"?a.includeHtml:!0;return Ip(l,r,c)}function Ip(l,u,a){if(F1(l)){if("value"in l)return l.type==="html"&&!a?"":l.value;if(u&&"alt"in l&&l.alt)return l.alt;if("children"in l)return Vh(l.children,u,a)}return Array.isArray(l)?Vh(l,u,a):""}function Vh(l,u,a){const r=[];let c=-1;for(;++c<l.length;)r[c]=Ip(l[c],u,a);return r.join("")}function F1(l){return!!(l&&typeof l=="object")}const Yh=document.createElement("i");function gc(l){const u="&"+l+";";Yh.innerHTML=u;const a=Yh.textContent;return a.charCodeAt(a.length-1)===59&&l!=="semi"||a===u?!1:a}function Xe(l,u,a,r){const c=l.length;let m=0,f;if(u<0?u=-u>c?0:c+u:u=u>c?c:u,a=a>0?a:0,r.length<1e4)f=Array.from(r),f.unshift(u,a),l.splice(...f);else for(a&&l.splice(u,a);m<r.length;)f=r.slice(m,m+1e4),f.unshift(u,0),l.splice(...f),m+=1e4,u+=1e4}function $e(l,u){return l.length>0?(Xe(l,l.length,0,u),l):u}const Qh={}.hasOwnProperty;function Xp(l){const u={};let a=-1;for(;++a<l.length;)Z1(u,l[a]);return u}function Z1(l,u){let a;for(a in u){const c=(Qh.call(l,a)?l[a]:void 0)||(l[a]={}),m=u[a];let f;if(m)for(f in m){Qh.call(c,f)||(c[f]=[]);const h=m[f];K1(c[f],Array.isArray(h)?h:h?[h]:[])}}}function K1(l,u){let a=-1;const r=[];for(;++a<u.length;)(u[a].add==="after"?l:r).push(u[a]);Xe(l,0,0,r)}function Hp(l,u){const a=Number.parseInt(l,u);return a<9||a===11||a>13&&a<32||a>126&&a<160||a>55295&&a<57344||a>64975&&a<65008||(a&65535)===65535||(a&65535)===65534||a>1114111?"�":String.fromCodePoint(a)}function lt(l){return l.replace(/[\t\n\r ]+/g," ").replace(/^ | $/g,"").toLowerCase().toUpperCase()}const be=il(/[A-Za-z]/),pe=il(/[\dA-Za-z]/),J1=il(/[#-'*+\--9=?A-Z^-~]/);function tr(l){return l!==null&&(l<32||l===127)}const ec=il(/\d/),W1=il(/[\dA-Fa-f]/),$1=il(/[!-/:-@[-`{-~]/);function dn(l){return l!==null&&l<-2}function qn(l){return l!==null&&(l<0||l===32)}function kn(l){return l===-2||l===-1||l===32}const rr=il(new RegExp("\\p{P}|\\p{S}","u")),Sl=il(/\s/);function il(l){return u;function u(a){return a!==null&&a>-1&&l.test(String.fromCharCode(a))}}function xi(l){const u=[];let a=-1,r=0,c=0;for(;++a<l.length;){const m=l.charCodeAt(a);let f="";if(m===37&&pe(l.charCodeAt(a+1))&&pe(l.charCodeAt(a+2)))c=2;else if(m<128)/[!#$&-;=?-Z_a-z~]/.test(String.fromCharCode(m))||(f=String.fromCharCode(m));else if(m>55295&&m<57344){const h=l.charCodeAt(a+1);m<56320&&h>56319&&h<57344?(f=String.fromCharCode(m,h),c=1):f="�"}else f=String.fromCharCode(m);f&&(u.push(l.slice(r,a),encodeURIComponent(f)),r=a+c+1,f=""),c&&(a+=c,c=0)}return u.join("")+l.slice(r)}function Cn(l,u,a,r){const c=r?r-1:Number.POSITIVE_INFINITY;let m=0;return f;function f(p){return kn(p)?(l.enter(a),h(p)):u(p)}function h(p){return kn(p)&&m++<c?(l.consume(p),h):(l.exit(a),u(p))}}const P1={tokenize:nv};function nv(l){const u=l.attempt(this.parser.constructs.contentInitial,r,c);let a;return u;function r(h){if(h===null){l.consume(h);return}return l.enter("lineEnding"),l.consume(h),l.exit("lineEnding"),Cn(l,u,"linePrefix")}function c(h){return l.enter("paragraph"),m(h)}function m(h){const p=l.enter("chunkText",{contentType:"text",previous:a});return a&&(a.next=p),a=p,f(h)}function f(h){if(h===null){l.exit("chunkText"),l.exit("paragraph"),l.consume(h);return}return dn(h)?(l.consume(h),l.exit("chunkText"),m):(l.consume(h),f)}}const ev={tokenize:tv},Fh={tokenize:lv};function tv(l){const u=this,a=[];let r=0,c,m,f;return h;function h(q){if(r<a.length){const on=a[r];return u.containerState=on[1],l.attempt(on[0].continuation,p,d)(q)}return d(q)}function p(q){if(r++,u.containerState._closeFlow){u.containerState._closeFlow=void 0,c&&F();const on=u.events.length;let mn=on,B;for(;mn--;)if(u.events[mn][0]==="exit"&&u.events[mn][1].type==="chunkFlow"){B=u.events[mn][1].end;break}O(r);let D=on;for(;D<u.events.length;)u.events[D][1].end={...B},D++;return Xe(u.events,mn+1,0,u.events.slice(on)),u.events.length=D,d(q)}return h(q)}function d(q){if(r===a.length){if(!c)return E(q);if(c.currentConstruct&&c.currentConstruct.concrete)return z(q);u.interrupt=!!(c.currentConstruct&&!c._gfmTableDynamicInterruptHack)}return u.containerState={},l.check(Fh,_,y)(q)}function _(q){return c&&F(),O(r),E(q)}function y(q){return u.parser.lazy[u.now().line]=r!==a.length,f=u.now().offset,z(q)}function E(q){return u.containerState={},l.attempt(Fh,b,z)(q)}function b(q){return r++,a.push([u.currentConstruct,u.containerState]),E(q)}function z(q){if(q===null){c&&F(),O(0),l.consume(q);return}return c=c||u.parser.flow(u.now()),l.enter("chunkFlow",{_tokenizer:c,contentType:"flow",previous:m}),I(q)}function I(q){if(q===null){Y(l.exit("chunkFlow"),!0),O(0),l.consume(q);return}return dn(q)?(l.consume(q),Y(l.exit("chunkFlow")),r=0,u.interrupt=void 0,h):(l.consume(q),I)}function Y(q,on){const mn=u.sliceStream(q);if(on&&mn.push(null),q.previous=m,m&&(m.next=q),m=q,c.defineSkip(q.start),c.write(mn),u.parser.lazy[q.start.line]){let B=c.events.length;for(;B--;)if(c.events[B][1].start.offset<f&&(!c.events[B][1].end||c.events[B][1].end.offset>f))return;const D=u.events.length;let K=D,tn,w;for(;K--;)if(u.events[K][0]==="exit"&&u.events[K][1].type==="chunkFlow"){if(tn){w=u.events[K][1].end;break}tn=!0}for(O(r),B=D;B<u.events.length;)u.events[B][1].end={...w},B++;Xe(u.events,K+1,0,u.events.slice(D)),u.events.length=B}}function O(q){let on=a.length;for(;on-- >q;){const mn=a[on];u.containerState=mn[1],mn[0].exit.call(u,l)}a.length=q}function F(){c.write([null]),m=void 0,c=void 0,u.containerState._closeFlow=void 0}}function lv(l,u,a){return Cn(l,l.attempt(this.parser.constructs.document,u,a),"linePrefix",this.parser.constructs.disable.null.includes("codeIndented")?void 0:4)}function bi(l){if(l===null||qn(l)||Sl(l))return 1;if(rr(l))return 2}function sr(l,u,a){const r=[];let c=-1;for(;++c<l.length;){const m=l[c].resolveAll;m&&!r.includes(m)&&(u=m(u,a),r.push(m))}return u}const tc={name:"attention",resolveAll:iv,tokenize:av};function iv(l,u){let a=-1,r,c,m,f,h,p,d,_;for(;++a<l.length;)if(l[a][0]==="enter"&&l[a][1].type==="attentionSequence"&&l[a][1]._close){for(r=a;r--;)if(l[r][0]==="exit"&&l[r][1].type==="attentionSequence"&&l[r][1]._open&&u.sliceSerialize(l[r][1]).charCodeAt(0)===u.sliceSerialize(l[a][1]).charCodeAt(0)){if((l[r][1]._close||l[a][1]._open)&&(l[a][1].end.offset-l[a][1].start.offset)%3&&!((l[r][1].end.offset-l[r][1].start.offset+l[a][1].end.offset-l[a][1].start.offset)%3))continue;p=l[r][1].end.offset-l[r][1].start.offset>1&&l[a][1].end.offset-l[a][1].start.offset>1?2:1;const y={...l[r][1].end},E={...l[a][1].start};Zh(y,-p),Zh(E,p),f={type:p>1?"strongSequence":"emphasisSequence",start:y,end:{...l[r][1].end}},h={type:p>1?"strongSequence":"emphasisSequence",start:{...l[a][1].start},end:E},m={type:p>1?"strongText":"emphasisText",start:{...l[r][1].end},end:{...l[a][1].start}},c={type:p>1?"strong":"emphasis",start:{...f.start},end:{...h.end}},l[r][1].end={...f.start},l[a][1].start={...h.end},d=[],l[r][1].end.offset-l[r][1].start.offset&&(d=$e(d,[["enter",l[r][1],u],["exit",l[r][1],u]])),d=$e(d,[["enter",c,u],["enter",f,u],["exit",f,u],["enter",m,u]]),d=$e(d,sr(u.parser.constructs.insideSpan.null,l.slice(r+1,a),u)),d=$e(d,[["exit",m,u],["enter",h,u],["exit",h,u],["exit",c,u]]),l[a][1].end.offset-l[a][1].start.offset?(_=2,d=$e(d,[["enter",l[a][1],u],["exit",l[a][1],u]])):_=0,Xe(l,r-1,a-r+3,d),a=r+d.length-_-2;break}}for(a=-1;++a<l.length;)l[a][1].type==="attentionSequence"&&(l[a][1].type="data");return l}function av(l,u){const a=this.parser.constructs.attentionMarkers.null,r=this.previous,c=bi(r);let m;return f;function f(p){return m=p,l.enter("attentionSequence"),h(p)}function h(p){if(p===m)return l.consume(p),h;const d=l.exit("attentionSequence"),_=bi(p),y=!_||_===2&&c||a.includes(p),E=!c||c===2&&_||a.includes(r);return d._open=!!(m===42?y:y&&(c||!E)),d._close=!!(m===42?E:E&&(_||!y)),u(p)}}function Zh(l,u){l.column+=u,l.offset+=u,l._bufferIndex+=u}const uv={name:"autolink",tokenize:rv};function rv(l,u,a){let r=0;return c;function c(b){return l.enter("autolink"),l.enter("autolinkMarker"),l.consume(b),l.exit("autolinkMarker"),l.enter("autolinkProtocol"),m}function m(b){return be(b)?(l.consume(b),f):b===64?a(b):d(b)}function f(b){return b===43||b===45||b===46||pe(b)?(r=1,h(b)):d(b)}function h(b){return b===58?(l.consume(b),r=0,p):(b===43||b===45||b===46||pe(b))&&r++<32?(l.consume(b),h):(r=0,d(b))}function p(b){return b===62?(l.exit("autolinkProtocol"),l.enter("autolinkMarker"),l.consume(b),l.exit("autolinkMarker"),l.exit("autolink"),u):b===null||b===32||b===60||tr(b)?a(b):(l.consume(b),p)}function d(b){return b===64?(l.consume(b),_):J1(b)?(l.consume(b),d):a(b)}function _(b){return pe(b)?y(b):a(b)}function y(b){return b===46?(l.consume(b),r=0,_):b===62?(l.exit("autolinkProtocol").type="autolinkEmail",l.enter("autolinkMarker"),l.consume(b),l.exit("autolinkMarker"),l.exit("autolink"),u):E(b)}function E(b){if((b===45||pe(b))&&r++<63){const z=b===45?E:y;return l.consume(b),z}return a(b)}}const Ca={partial:!0,tokenize:sv};function sv(l,u,a){return r;function r(m){return kn(m)?Cn(l,c,"linePrefix")(m):c(m)}function c(m){return m===null||dn(m)?u(m):a(m)}}const jp={continuation:{tokenize:cv},exit:fv,name:"blockQuote",tokenize:ov};function ov(l,u,a){const r=this;return c;function c(f){if(f===62){const h=r.containerState;return h.open||(l.enter("blockQuote",{_container:!0}),h.open=!0),l.enter("blockQuotePrefix"),l.enter("blockQuoteMarker"),l.consume(f),l.exit("blockQuoteMarker"),m}return a(f)}function m(f){return kn(f)?(l.enter("blockQuotePrefixWhitespace"),l.consume(f),l.exit("blockQuotePrefixWhitespace"),l.exit("blockQuotePrefix"),u):(l.exit("blockQuotePrefix"),u(f))}}function cv(l,u,a){const r=this;return c;function c(f){return kn(f)?Cn(l,m,"linePrefix",r.parser.constructs.disable.null.includes("codeIndented")?void 0:4)(f):m(f)}function m(f){return l.attempt(jp,u,a)(f)}}function fv(l){l.exit("blockQuote")}const qp={name:"characterEscape",tokenize:mv};function mv(l,u,a){return r;function r(m){return l.enter("characterEscape"),l.enter("escapeMarker"),l.consume(m),l.exit("escapeMarker"),c}function c(m){return $1(m)?(l.enter("characterEscapeValue"),l.consume(m),l.exit("characterEscapeValue"),l.exit("characterEscape"),u):a(m)}}const Vp={name:"characterReference",tokenize:dv};function dv(l,u,a){const r=this;let c=0,m,f;return h;function h(y){return l.enter("characterReference"),l.enter("characterReferenceMarker"),l.consume(y),l.exit("characterReferenceMarker"),p}function p(y){return y===35?(l.enter("characterReferenceMarkerNumeric"),l.consume(y),l.exit("characterReferenceMarkerNumeric"),d):(l.enter("characterReferenceValue"),m=31,f=pe,_(y))}function d(y){return y===88||y===120?(l.enter("characterReferenceMarkerHexadecimal"),l.consume(y),l.exit("characterReferenceMarkerHexadecimal"),l.enter("characterReferenceValue"),m=6,f=W1,_):(l.enter("characterReferenceValue"),m=7,f=ec,_(y))}function _(y){if(y===59&&c){const E=l.exit("characterReferenceValue");return f===pe&&!gc(r.sliceSerialize(E))?a(y):(l.enter("characterReferenceMarker"),l.consume(y),l.exit("characterReferenceMarker"),l.exit("characterReference"),u)}return f(y)&&c++<m?(l.consume(y),_):a(y)}}const Kh={partial:!0,tokenize:pv},Jh={concrete:!0,name:"codeFenced",tokenize:hv};function hv(l,u,a){const r=this,c={partial:!0,tokenize:mn};let m=0,f=0,h;return p;function p(B){return d(B)}function d(B){const D=r.events[r.events.length-1];return m=D&&D[1].type==="linePrefix"?D[2].sliceSerialize(D[1],!0).length:0,h=B,l.enter("codeFenced"),l.enter("codeFencedFence"),l.enter("codeFencedFenceSequence"),_(B)}function _(B){return B===h?(f++,l.consume(B),_):f<3?a(B):(l.exit("codeFencedFenceSequence"),kn(B)?Cn(l,y,"whitespace")(B):y(B))}function y(B){return B===null||dn(B)?(l.exit("codeFencedFence"),r.interrupt?u(B):l.check(Kh,I,on)(B)):(l.enter("codeFencedFenceInfo"),l.enter("chunkString",{contentType:"string"}),E(B))}function E(B){return B===null||dn(B)?(l.exit("chunkString"),l.exit("codeFencedFenceInfo"),y(B)):kn(B)?(l.exit("chunkString"),l.exit("codeFencedFenceInfo"),Cn(l,b,"whitespace")(B)):B===96&&B===h?a(B):(l.consume(B),E)}function b(B){return B===null||dn(B)?y(B):(l.enter("codeFencedFenceMeta"),l.enter("chunkString",{contentType:"string"}),z(B))}function z(B){return B===null||dn(B)?(l.exit("chunkString"),l.exit("codeFencedFenceMeta"),y(B)):B===96&&B===h?a(B):(l.consume(B),z)}function I(B){return l.attempt(c,on,Y)(B)}function Y(B){return l.enter("lineEnding"),l.consume(B),l.exit("lineEnding"),O}function O(B){return m>0&&kn(B)?Cn(l,F,"linePrefix",m+1)(B):F(B)}function F(B){return B===null||dn(B)?l.check(Kh,I,on)(B):(l.enter("codeFlowValue"),q(B))}function q(B){return B===null||dn(B)?(l.exit("codeFlowValue"),F(B)):(l.consume(B),q)}function on(B){return l.exit("codeFenced"),u(B)}function mn(B,D,K){let tn=0;return w;function w(W){return B.enter("lineEnding"),B.consume(W),B.exit("lineEnding"),nn}function nn(W){return B.enter("codeFencedFence"),kn(W)?Cn(B,P,"linePrefix",r.parser.constructs.disable.null.includes("codeIndented")?void 0:4)(W):P(W)}function P(W){return W===h?(B.enter("codeFencedFenceSequence"),un(W)):K(W)}function un(W){return W===h?(tn++,B.consume(W),un):tn>=f?(B.exit("codeFencedFenceSequence"),kn(W)?Cn(B,ln,"whitespace")(W):ln(W)):K(W)}function ln(W){return W===null||dn(W)?(B.exit("codeFencedFence"),D(W)):K(W)}}}function pv(l,u,a){const r=this;return c;function c(f){return f===null?a(f):(l.enter("lineEnding"),l.consume(f),l.exit("lineEnding"),m)}function m(f){return r.parser.lazy[r.now().line]?a(f):u(f)}}const Bo={name:"codeIndented",tokenize:yv},gv={partial:!0,tokenize:_v};function yv(l,u,a){const r=this;return c;function c(d){return l.enter("codeIndented"),Cn(l,m,"linePrefix",5)(d)}function m(d){const _=r.events[r.events.length-1];return _&&_[1].type==="linePrefix"&&_[2].sliceSerialize(_[1],!0).length>=4?f(d):a(d)}function f(d){return d===null?p(d):dn(d)?l.attempt(gv,f,p)(d):(l.enter("codeFlowValue"),h(d))}function h(d){return d===null||dn(d)?(l.exit("codeFlowValue"),f(d)):(l.consume(d),h)}function p(d){return l.exit("codeIndented"),u(d)}}function _v(l,u,a){const r=this;return c;function c(f){return r.parser.lazy[r.now().line]?a(f):dn(f)?(l.enter("lineEnding"),l.consume(f),l.exit("lineEnding"),c):Cn(l,m,"linePrefix",5)(f)}function m(f){const h=r.events[r.events.length-1];return h&&h[1].type==="linePrefix"&&h[2].sliceSerialize(h[1],!0).length>=4?u(f):dn(f)?c(f):a(f)}}const vv={name:"codeText",previous:Ev,resolve:bv,tokenize:xv};function bv(l){let u=l.length-4,a=3,r,c;if((l[a][1].type==="lineEnding"||l[a][1].type==="space")&&(l[u][1].type==="lineEnding"||l[u][1].type==="space")){for(r=a;++r<u;)if(l[r][1].type==="codeTextData"){l[a][1].type="codeTextPadding",l[u][1].type="codeTextPadding",a+=2,u-=2;break}}for(r=a-1,u++;++r<=u;)c===void 0?r!==u&&l[r][1].type!=="lineEnding"&&(c=r):(r===u||l[r][1].type==="lineEnding")&&(l[c][1].type="codeTextData",r!==c+2&&(l[c][1].end=l[r-1][1].end,l.splice(c+2,r-c-2),u-=r-c-2,r=c+2),c=void 0);return l}function Ev(l){return l!==96||this.events[this.events.length-1][1].type==="characterEscape"}function xv(l,u,a){let r=0,c,m;return f;function f(y){return l.enter("codeText"),l.enter("codeTextSequence"),h(y)}function h(y){return y===96?(l.consume(y),r++,h):(l.exit("codeTextSequence"),p(y))}function p(y){return y===null?a(y):y===32?(l.enter("space"),l.consume(y),l.exit("space"),p):y===96?(m=l.enter("codeTextSequence"),c=0,_(y)):dn(y)?(l.enter("lineEnding"),l.consume(y),l.exit("lineEnding"),p):(l.enter("codeTextData"),d(y))}function d(y){return y===null||y===32||y===96||dn(y)?(l.exit("codeTextData"),p(y)):(l.consume(y),d)}function _(y){return y===96?(l.consume(y),c++,_):c===r?(l.exit("codeTextSequence"),l.exit("codeText"),u(y)):(m.type="codeTextData",d(y))}}class Tv{constructor(u){this.left=u?[...u]:[],this.right=[]}get(u){if(u<0||u>=this.left.length+this.right.length)throw new RangeError("Cannot access index `"+u+"` in a splice buffer of size `"+(this.left.length+this.right.length)+"`");return u<this.left.length?this.left[u]:this.right[this.right.length-u+this.left.length-1]}get length(){return this.left.length+this.right.length}shift(){return this.setCursor(0),this.right.pop()}slice(u,a){const r=a??Number.POSITIVE_INFINITY;return r<this.left.length?this.left.slice(u,r):u>this.left.length?this.right.slice(this.right.length-r+this.left.length,this.right.length-u+this.left.length).reverse():this.left.slice(u).concat(this.right.slice(this.right.length-r+this.left.length).reverse())}splice(u,a,r){const c=a||0;this.setCursor(Math.trunc(u));const m=this.right.splice(this.right.length-c,Number.POSITIVE_INFINITY);return r&&ba(this.left,r),m.reverse()}pop(){return this.setCursor(Number.POSITIVE_INFINITY),this.left.pop()}push(u){this.setCursor(Number.POSITIVE_INFINITY),this.left.push(u)}pushMany(u){this.setCursor(Number.POSITIVE_INFINITY),ba(this.left,u)}unshift(u){this.setCursor(0),this.right.push(u)}unshiftMany(u){this.setCursor(0),ba(this.right,u.reverse())}setCursor(u){if(!(u===this.left.length||u>this.left.length&&this.right.length===0||u<0&&this.left.length===0))if(u<this.left.length){const a=this.left.splice(u,Number.POSITIVE_INFINITY);ba(this.right,a.reverse())}else{const a=this.right.splice(this.left.length+this.right.length-u,Number.POSITIVE_INFINITY);ba(this.left,a.reverse())}}}function ba(l,u){let a=0;if(u.length<1e4)l.push(...u);else for(;a<u.length;)l.push(...u.slice(a,a+1e4)),a+=1e4}function Yp(l){const u={};let a=-1,r,c,m,f,h,p,d;const _=new Tv(l);for(;++a<_.length;){for(;a in u;)a=u[a];if(r=_.get(a),a&&r[1].type==="chunkFlow"&&_.get(a-1)[1].type==="listItemPrefix"&&(p=r[1]._tokenizer.events,m=0,m<p.length&&p[m][1].type==="lineEndingBlank"&&(m+=2),m<p.length&&p[m][1].type==="content"))for(;++m<p.length&&p[m][1].type!=="content";)p[m][1].type==="chunkText"&&(p[m][1]._isInFirstContentOfListItem=!0,m++);if(r[0]==="enter")r[1].contentType&&(Object.assign(u,Sv(_,a)),a=u[a],d=!0);else if(r[1]._container){for(m=a,c=void 0;m--;)if(f=_.get(m),f[1].type==="lineEnding"||f[1].type==="lineEndingBlank")f[0]==="enter"&&(c&&(_.get(c)[1].type="lineEndingBlank"),f[1].type="lineEnding",c=m);else if(!(f[1].type==="linePrefix"||f[1].type==="listItemIndent"))break;c&&(r[1].end={..._.get(c)[1].start},h=_.slice(c,a),h.unshift(r),_.splice(c,a-c+1,h))}}return Xe(l,0,Number.POSITIVE_INFINITY,_.slice(0)),!d}function Sv(l,u){const a=l.get(u)[1],r=l.get(u)[2];let c=u-1;const m=[];let f=a._tokenizer;f||(f=r.parser[a.contentType](a.start),a._contentTypeTextTrailing&&(f._contentTypeTextTrailing=!0));const h=f.events,p=[],d={};let _,y,E=-1,b=a,z=0,I=0;const Y=[I];for(;b;){for(;l.get(++c)[1]!==b;);m.push(c),b._tokenizer||(_=r.sliceStream(b),b.next||_.push(null),y&&f.defineSkip(b.start),b._isInFirstContentOfListItem&&(f._gfmTasklistFirstContentOfListItem=!0),f.write(_),b._isInFirstContentOfListItem&&(f._gfmTasklistFirstContentOfListItem=void 0)),y=b,b=b.next}for(b=a;++E<h.length;)h[E][0]==="exit"&&h[E-1][0]==="enter"&&h[E][1].type===h[E-1][1].type&&h[E][1].start.line!==h[E][1].end.line&&(I=E+1,Y.push(I),b._tokenizer=void 0,b.previous=void 0,b=b.next);for(f.events=[],b?(b._tokenizer=void 0,b.previous=void 0):Y.pop(),E=Y.length;E--;){const O=h.slice(Y[E],Y[E+1]),F=m.pop();p.push([F,F+O.length-1]),l.splice(F,2,O)}for(p.reverse(),E=-1;++E<p.length;)d[z+p[E][0]]=z+p[E][1],z+=p[E][1]-p[E][0]-1;return d}const kv={resolve:zv,tokenize:Rv},Av={partial:!0,tokenize:wv};function zv(l){return Yp(l),l}function Rv(l,u){let a;return r;function r(h){return l.enter("content"),a=l.enter("chunkContent",{contentType:"content"}),c(h)}function c(h){return h===null?m(h):dn(h)?l.check(Av,f,m)(h):(l.consume(h),c)}function m(h){return l.exit("chunkContent"),l.exit("content"),u(h)}function f(h){return l.consume(h),l.exit("chunkContent"),a.next=l.enter("chunkContent",{contentType:"content",previous:a}),a=a.next,c}}function wv(l,u,a){const r=this;return c;function c(f){return l.exit("chunkContent"),l.enter("lineEnding"),l.consume(f),l.exit("lineEnding"),Cn(l,m,"linePrefix")}function m(f){if(f===null||dn(f))return a(f);const h=r.events[r.events.length-1];return!r.parser.constructs.disable.null.includes("codeIndented")&&h&&h[1].type==="linePrefix"&&h[2].sliceSerialize(h[1],!0).length>=4?u(f):l.interrupt(r.parser.constructs.flow,a,u)(f)}}function Qp(l,u,a,r,c,m,f,h,p){const d=p||Number.POSITIVE_INFINITY;let _=0;return y;function y(O){return O===60?(l.enter(r),l.enter(c),l.enter(m),l.consume(O),l.exit(m),E):O===null||O===32||O===41||tr(O)?a(O):(l.enter(r),l.enter(f),l.enter(h),l.enter("chunkString",{contentType:"string"}),I(O))}function E(O){return O===62?(l.enter(m),l.consume(O),l.exit(m),l.exit(c),l.exit(r),u):(l.enter(h),l.enter("chunkString",{contentType:"string"}),b(O))}function b(O){return O===62?(l.exit("chunkString"),l.exit(h),E(O)):O===null||O===60||dn(O)?a(O):(l.consume(O),O===92?z:b)}function z(O){return O===60||O===62||O===92?(l.consume(O),b):b(O)}function I(O){return!_&&(O===null||O===41||qn(O))?(l.exit("chunkString"),l.exit(h),l.exit(f),l.exit(r),u(O)):_<d&&O===40?(l.consume(O),_++,I):O===41?(l.consume(O),_--,I):O===null||O===32||O===40||tr(O)?a(O):(l.consume(O),O===92?Y:I)}function Y(O){return O===40||O===41||O===92?(l.consume(O),I):I(O)}}function Fp(l,u,a,r,c,m){const f=this;let h=0,p;return d;function d(b){return l.enter(r),l.enter(c),l.consume(b),l.exit(c),l.enter(m),_}function _(b){return h>999||b===null||b===91||b===93&&!p||b===94&&!h&&"_hiddenFootnoteSupport"in f.parser.constructs?a(b):b===93?(l.exit(m),l.enter(c),l.consume(b),l.exit(c),l.exit(r),u):dn(b)?(l.enter("lineEnding"),l.consume(b),l.exit("lineEnding"),_):(l.enter("chunkString",{contentType:"string"}),y(b))}function y(b){return b===null||b===91||b===93||dn(b)||h++>999?(l.exit("chunkString"),_(b)):(l.consume(b),p||(p=!kn(b)),b===92?E:y)}function E(b){return b===91||b===92||b===93?(l.consume(b),h++,y):y(b)}}function Zp(l,u,a,r,c,m){let f;return h;function h(E){return E===34||E===39||E===40?(l.enter(r),l.enter(c),l.consume(E),l.exit(c),f=E===40?41:E,p):a(E)}function p(E){return E===f?(l.enter(c),l.consume(E),l.exit(c),l.exit(r),u):(l.enter(m),d(E))}function d(E){return E===f?(l.exit(m),p(f)):E===null?a(E):dn(E)?(l.enter("lineEnding"),l.consume(E),l.exit("lineEnding"),Cn(l,d,"linePrefix")):(l.enter("chunkString",{contentType:"string"}),_(E))}function _(E){return E===f||E===null||dn(E)?(l.exit("chunkString"),d(E)):(l.consume(E),E===92?y:_)}function y(E){return E===f||E===92?(l.consume(E),_):_(E)}}function ka(l,u){let a;return r;function r(c){return dn(c)?(l.enter("lineEnding"),l.consume(c),l.exit("lineEnding"),a=!0,r):kn(c)?Cn(l,r,a?"linePrefix":"lineSuffix")(c):u(c)}}const Cv={name:"definition",tokenize:Dv},Nv={partial:!0,tokenize:Ov};function Dv(l,u,a){const r=this;let c;return m;function m(b){return l.enter("definition"),f(b)}function f(b){return Fp.call(r,l,h,a,"definitionLabel","definitionLabelMarker","definitionLabelString")(b)}function h(b){return c=lt(r.sliceSerialize(r.events[r.events.length-1][1]).slice(1,-1)),b===58?(l.enter("definitionMarker"),l.consume(b),l.exit("definitionMarker"),p):a(b)}function p(b){return qn(b)?ka(l,d)(b):d(b)}function d(b){return Qp(l,_,a,"definitionDestination","definitionDestinationLiteral","definitionDestinationLiteralMarker","definitionDestinationRaw","definitionDestinationString")(b)}function _(b){return l.attempt(Nv,y,y)(b)}function y(b){return kn(b)?Cn(l,E,"whitespace")(b):E(b)}function E(b){return b===null||dn(b)?(l.exit("definition"),r.parser.defined.push(c),u(b)):a(b)}}function Ov(l,u,a){return r;function r(h){return qn(h)?ka(l,c)(h):a(h)}function c(h){return Zp(l,m,a,"definitionTitle","definitionTitleMarker","definitionTitleString")(h)}function m(h){return kn(h)?Cn(l,f,"whitespace")(h):f(h)}function f(h){return h===null||dn(h)?u(h):a(h)}}const Mv={name:"hardBreakEscape",tokenize:Lv};function Lv(l,u,a){return r;function r(m){return l.enter("hardBreakEscape"),l.consume(m),c}function c(m){return dn(m)?(l.exit("hardBreakEscape"),u(m)):a(m)}}const Uv={name:"headingAtx",resolve:Bv,tokenize:Gv};function Bv(l,u){let a=l.length-2,r=3,c,m;return l[r][1].type==="whitespace"&&(r+=2),a-2>r&&l[a][1].type==="whitespace"&&(a-=2),l[a][1].type==="atxHeadingSequence"&&(r===a-1||a-4>r&&l[a-2][1].type==="whitespace")&&(a-=r+1===a?2:4),a>r&&(c={type:"atxHeadingText",start:l[r][1].start,end:l[a][1].end},m={type:"chunkText",start:l[r][1].start,end:l[a][1].end,contentType:"text"},Xe(l,r,a-r+1,[["enter",c,u],["enter",m,u],["exit",m,u],["exit",c,u]])),l}function Gv(l,u,a){let r=0;return c;function c(_){return l.enter("atxHeading"),m(_)}function m(_){return l.enter("atxHeadingSequence"),f(_)}function f(_){return _===35&&r++<6?(l.consume(_),f):_===null||qn(_)?(l.exit("atxHeadingSequence"),h(_)):a(_)}function h(_){return _===35?(l.enter("atxHeadingSequence"),p(_)):_===null||dn(_)?(l.exit("atxHeading"),u(_)):kn(_)?Cn(l,h,"whitespace")(_):(l.enter("atxHeadingText"),d(_))}function p(_){return _===35?(l.consume(_),p):(l.exit("atxHeadingSequence"),h(_))}function d(_){return _===null||_===35||qn(_)?(l.exit("atxHeadingText"),h(_)):(l.consume(_),d)}}const Iv=["address","article","aside","base","basefont","blockquote","body","caption","center","col","colgroup","dd","details","dialog","dir","div","dl","dt","fieldset","figcaption","figure","footer","form","frame","frameset","h1","h2","h3","h4","h5","h6","head","header","hr","html","iframe","legend","li","link","main","menu","menuitem","nav","noframes","ol","optgroup","option","p","param","search","section","summary","table","tbody","td","tfoot","th","thead","title","tr","track","ul"],Wh=["pre","script","style","textarea"],Xv={concrete:!0,name:"htmlFlow",resolveTo:qv,tokenize:Vv},Hv={partial:!0,tokenize:Qv},jv={partial:!0,tokenize:Yv};function qv(l){let u=l.length;for(;u--&&!(l[u][0]==="enter"&&l[u][1].type==="htmlFlow"););return u>1&&l[u-2][1].type==="linePrefix"&&(l[u][1].start=l[u-2][1].start,l[u+1][1].start=l[u-2][1].start,l.splice(u-2,2)),l}function Vv(l,u,a){const r=this;let c,m,f,h,p;return d;function d(x){return _(x)}function _(x){return l.enter("htmlFlow"),l.enter("htmlFlowData"),l.consume(x),y}function y(x){return x===33?(l.consume(x),E):x===47?(l.consume(x),m=!0,I):x===63?(l.consume(x),c=3,r.interrupt?u:T):be(x)?(l.consume(x),f=String.fromCharCode(x),Y):a(x)}function E(x){return x===45?(l.consume(x),c=2,b):x===91?(l.consume(x),c=5,h=0,z):be(x)?(l.consume(x),c=4,r.interrupt?u:T):a(x)}function b(x){return x===45?(l.consume(x),r.interrupt?u:T):a(x)}function z(x){const en="CDATA[";return x===en.charCodeAt(h++)?(l.consume(x),h===en.length?r.interrupt?u:P:z):a(x)}function I(x){return be(x)?(l.consume(x),f=String.fromCharCode(x),Y):a(x)}function Y(x){if(x===null||x===47||x===62||qn(x)){const en=x===47,pn=f.toLowerCase();return!en&&!m&&Wh.includes(pn)?(c=1,r.interrupt?u(x):P(x)):Iv.includes(f.toLowerCase())?(c=6,en?(l.consume(x),O):r.interrupt?u(x):P(x)):(c=7,r.interrupt&&!r.parser.lazy[r.now().line]?a(x):m?F(x):q(x))}return x===45||pe(x)?(l.consume(x),f+=String.fromCharCode(x),Y):a(x)}function O(x){return x===62?(l.consume(x),r.interrupt?u:P):a(x)}function F(x){return kn(x)?(l.consume(x),F):w(x)}function q(x){return x===47?(l.consume(x),w):x===58||x===95||be(x)?(l.consume(x),on):kn(x)?(l.consume(x),q):w(x)}function on(x){return x===45||x===46||x===58||x===95||pe(x)?(l.consume(x),on):mn(x)}function mn(x){return x===61?(l.consume(x),B):kn(x)?(l.consume(x),mn):q(x)}function B(x){return x===null||x===60||x===61||x===62||x===96?a(x):x===34||x===39?(l.consume(x),p=x,D):kn(x)?(l.consume(x),B):K(x)}function D(x){return x===p?(l.consume(x),p=null,tn):x===null||dn(x)?a(x):(l.consume(x),D)}function K(x){return x===null||x===34||x===39||x===47||x===60||x===61||x===62||x===96||qn(x)?mn(x):(l.consume(x),K)}function tn(x){return x===47||x===62||kn(x)?q(x):a(x)}function w(x){return x===62?(l.consume(x),nn):a(x)}function nn(x){return x===null||dn(x)?P(x):kn(x)?(l.consume(x),nn):a(x)}function P(x){return x===45&&c===2?(l.consume(x),L):x===60&&c===1?(l.consume(x),Q):x===62&&c===4?(l.consume(x),k):x===63&&c===3?(l.consume(x),T):x===93&&c===5?(l.consume(x),En):dn(x)&&(c===6||c===7)?(l.exit("htmlFlowData"),l.check(Hv,X,un)(x)):x===null||dn(x)?(l.exit("htmlFlowData"),un(x)):(l.consume(x),P)}function un(x){return l.check(jv,ln,X)(x)}function ln(x){return l.enter("lineEnding"),l.consume(x),l.exit("lineEnding"),W}function W(x){return x===null||dn(x)?un(x):(l.enter("htmlFlowData"),P(x))}function L(x){return x===45?(l.consume(x),T):P(x)}function Q(x){return x===47?(l.consume(x),f="",sn):P(x)}function sn(x){if(x===62){const en=f.toLowerCase();return Wh.includes(en)?(l.consume(x),k):P(x)}return be(x)&&f.length<8?(l.consume(x),f+=String.fromCharCode(x),sn):P(x)}function En(x){return x===93?(l.consume(x),T):P(x)}function T(x){return x===62?(l.consume(x),k):x===45&&c===2?(l.consume(x),T):P(x)}function k(x){return x===null||dn(x)?(l.exit("htmlFlowData"),X(x)):(l.consume(x),k)}function X(x){return l.exit("htmlFlow"),u(x)}}function Yv(l,u,a){const r=this;return c;function c(f){return dn(f)?(l.enter("lineEnding"),l.consume(f),l.exit("lineEnding"),m):a(f)}function m(f){return r.parser.lazy[r.now().line]?a(f):u(f)}}function Qv(l,u,a){return r;function r(c){return l.enter("lineEnding"),l.consume(c),l.exit("lineEnding"),l.attempt(Ca,u,a)}}const Fv={name:"htmlText",tokenize:Zv};function Zv(l,u,a){const r=this;let c,m,f;return h;function h(T){return l.enter("htmlText"),l.enter("htmlTextData"),l.consume(T),p}function p(T){return T===33?(l.consume(T),d):T===47?(l.consume(T),mn):T===63?(l.consume(T),q):be(T)?(l.consume(T),K):a(T)}function d(T){return T===45?(l.consume(T),_):T===91?(l.consume(T),m=0,z):be(T)?(l.consume(T),F):a(T)}function _(T){return T===45?(l.consume(T),b):a(T)}function y(T){return T===null?a(T):T===45?(l.consume(T),E):dn(T)?(f=y,Q(T)):(l.consume(T),y)}function E(T){return T===45?(l.consume(T),b):y(T)}function b(T){return T===62?L(T):T===45?E(T):y(T)}function z(T){const k="CDATA[";return T===k.charCodeAt(m++)?(l.consume(T),m===k.length?I:z):a(T)}function I(T){return T===null?a(T):T===93?(l.consume(T),Y):dn(T)?(f=I,Q(T)):(l.consume(T),I)}function Y(T){return T===93?(l.consume(T),O):I(T)}function O(T){return T===62?L(T):T===93?(l.consume(T),O):I(T)}function F(T){return T===null||T===62?L(T):dn(T)?(f=F,Q(T)):(l.consume(T),F)}function q(T){return T===null?a(T):T===63?(l.consume(T),on):dn(T)?(f=q,Q(T)):(l.consume(T),q)}function on(T){return T===62?L(T):q(T)}function mn(T){return be(T)?(l.consume(T),B):a(T)}function B(T){return T===45||pe(T)?(l.consume(T),B):D(T)}function D(T){return dn(T)?(f=D,Q(T)):kn(T)?(l.consume(T),D):L(T)}function K(T){return T===45||pe(T)?(l.consume(T),K):T===47||T===62||qn(T)?tn(T):a(T)}function tn(T){return T===47?(l.consume(T),L):T===58||T===95||be(T)?(l.consume(T),w):dn(T)?(f=tn,Q(T)):kn(T)?(l.consume(T),tn):L(T)}function w(T){return T===45||T===46||T===58||T===95||pe(T)?(l.consume(T),w):nn(T)}function nn(T){return T===61?(l.consume(T),P):dn(T)?(f=nn,Q(T)):kn(T)?(l.consume(T),nn):tn(T)}function P(T){return T===null||T===60||T===61||T===62||T===96?a(T):T===34||T===39?(l.consume(T),c=T,un):dn(T)?(f=P,Q(T)):kn(T)?(l.consume(T),P):(l.consume(T),ln)}function un(T){return T===c?(l.consume(T),c=void 0,W):T===null?a(T):dn(T)?(f=un,Q(T)):(l.consume(T),un)}function ln(T){return T===null||T===34||T===39||T===60||T===61||T===96?a(T):T===47||T===62||qn(T)?tn(T):(l.consume(T),ln)}function W(T){return T===47||T===62||qn(T)?tn(T):a(T)}function L(T){return T===62?(l.consume(T),l.exit("htmlTextData"),l.exit("htmlText"),u):a(T)}function Q(T){return l.exit("htmlTextData"),l.enter("lineEnding"),l.consume(T),l.exit("lineEnding"),sn}function sn(T){return kn(T)?Cn(l,En,"linePrefix",r.parser.constructs.disable.null.includes("codeIndented")?void 0:4)(T):En(T)}function En(T){return l.enter("htmlTextData"),f(T)}}const yc={name:"labelEnd",resolveAll:$v,resolveTo:Pv,tokenize:n0},Kv={tokenize:e0},Jv={tokenize:t0},Wv={tokenize:l0};function $v(l){let u=-1;const a=[];for(;++u<l.length;){const r=l[u][1];if(a.push(l[u]),r.type==="labelImage"||r.type==="labelLink"||r.type==="labelEnd"){const c=r.type==="labelImage"?4:2;r.type="data",u+=c}}return l.length!==a.length&&Xe(l,0,l.length,a),l}function Pv(l,u){let a=l.length,r=0,c,m,f,h;for(;a--;)if(c=l[a][1],m){if(c.type==="link"||c.type==="labelLink"&&c._inactive)break;l[a][0]==="enter"&&c.type==="labelLink"&&(c._inactive=!0)}else if(f){if(l[a][0]==="enter"&&(c.type==="labelImage"||c.type==="labelLink")&&!c._balanced&&(m=a,c.type!=="labelLink")){r=2;break}}else c.type==="labelEnd"&&(f=a);const p={type:l[m][1].type==="labelLink"?"link":"image",start:{...l[m][1].start},end:{...l[l.length-1][1].end}},d={type:"label",start:{...l[m][1].start},end:{...l[f][1].end}},_={type:"labelText",start:{...l[m+r+2][1].end},end:{...l[f-2][1].start}};return h=[["enter",p,u],["enter",d,u]],h=$e(h,l.slice(m+1,m+r+3)),h=$e(h,[["enter",_,u]]),h=$e(h,sr(u.parser.constructs.insideSpan.null,l.slice(m+r+4,f-3),u)),h=$e(h,[["exit",_,u],l[f-2],l[f-1],["exit",d,u]]),h=$e(h,l.slice(f+1)),h=$e(h,[["exit",p,u]]),Xe(l,m,l.length,h),l}function n0(l,u,a){const r=this;let c=r.events.length,m,f;for(;c--;)if((r.events[c][1].type==="labelImage"||r.events[c][1].type==="labelLink")&&!r.events[c][1]._balanced){m=r.events[c][1];break}return h;function h(E){return m?m._inactive?y(E):(f=r.parser.defined.includes(lt(r.sliceSerialize({start:m.end,end:r.now()}))),l.enter("labelEnd"),l.enter("labelMarker"),l.consume(E),l.exit("labelMarker"),l.exit("labelEnd"),p):a(E)}function p(E){return E===40?l.attempt(Kv,_,f?_:y)(E):E===91?l.attempt(Jv,_,f?d:y)(E):f?_(E):y(E)}function d(E){return l.attempt(Wv,_,y)(E)}function _(E){return u(E)}function y(E){return m._balanced=!0,a(E)}}function e0(l,u,a){return r;function r(y){return l.enter("resource"),l.enter("resourceMarker"),l.consume(y),l.exit("resourceMarker"),c}function c(y){return qn(y)?ka(l,m)(y):m(y)}function m(y){return y===41?_(y):Qp(l,f,h,"resourceDestination","resourceDestinationLiteral","resourceDestinationLiteralMarker","resourceDestinationRaw","resourceDestinationString",32)(y)}function f(y){return qn(y)?ka(l,p)(y):_(y)}function h(y){return a(y)}function p(y){return y===34||y===39||y===40?Zp(l,d,a,"resourceTitle","resourceTitleMarker","resourceTitleString")(y):_(y)}function d(y){return qn(y)?ka(l,_)(y):_(y)}function _(y){return y===41?(l.enter("resourceMarker"),l.consume(y),l.exit("resourceMarker"),l.exit("resource"),u):a(y)}}function t0(l,u,a){const r=this;return c;function c(h){return Fp.call(r,l,m,f,"reference","referenceMarker","referenceString")(h)}function m(h){return r.parser.defined.includes(lt(r.sliceSerialize(r.events[r.events.length-1][1]).slice(1,-1)))?u(h):a(h)}function f(h){return a(h)}}function l0(l,u,a){return r;function r(m){return l.enter("reference"),l.enter("referenceMarker"),l.consume(m),l.exit("referenceMarker"),c}function c(m){return m===93?(l.enter("referenceMarker"),l.consume(m),l.exit("referenceMarker"),l.exit("reference"),u):a(m)}}const i0={name:"labelStartImage",resolveAll:yc.resolveAll,tokenize:a0};function a0(l,u,a){const r=this;return c;function c(h){return l.enter("labelImage"),l.enter("labelImageMarker"),l.consume(h),l.exit("labelImageMarker"),m}function m(h){return h===91?(l.enter("labelMarker"),l.consume(h),l.exit("labelMarker"),l.exit("labelImage"),f):a(h)}function f(h){return h===94&&"_hiddenFootnoteSupport"in r.parser.constructs?a(h):u(h)}}const u0={name:"labelStartLink",resolveAll:yc.resolveAll,tokenize:r0};function r0(l,u,a){const r=this;return c;function c(f){return l.enter("labelLink"),l.enter("labelMarker"),l.consume(f),l.exit("labelMarker"),l.exit("labelLink"),m}function m(f){return f===94&&"_hiddenFootnoteSupport"in r.parser.constructs?a(f):u(f)}}const Go={name:"lineEnding",tokenize:s0};function s0(l,u){return a;function a(r){return l.enter("lineEnding"),l.consume(r),l.exit("lineEnding"),Cn(l,u,"linePrefix")}}const er={name:"thematicBreak",tokenize:o0};function o0(l,u,a){let r=0,c;return m;function m(d){return l.enter("thematicBreak"),f(d)}function f(d){return c=d,h(d)}function h(d){return d===c?(l.enter("thematicBreakSequence"),p(d)):r>=3&&(d===null||dn(d))?(l.exit("thematicBreak"),u(d)):a(d)}function p(d){return d===c?(l.consume(d),r++,p):(l.exit("thematicBreakSequence"),kn(d)?Cn(l,h,"whitespace")(d):h(d))}}const we={continuation:{tokenize:d0},exit:p0,name:"list",tokenize:m0},c0={partial:!0,tokenize:g0},f0={partial:!0,tokenize:h0};function m0(l,u,a){const r=this,c=r.events[r.events.length-1];let m=c&&c[1].type==="linePrefix"?c[2].sliceSerialize(c[1],!0).length:0,f=0;return h;function h(b){const z=r.containerState.type||(b===42||b===43||b===45?"listUnordered":"listOrdered");if(z==="listUnordered"?!r.containerState.marker||b===r.containerState.marker:ec(b)){if(r.containerState.type||(r.containerState.type=z,l.enter(z,{_container:!0})),z==="listUnordered")return l.enter("listItemPrefix"),b===42||b===45?l.check(er,a,d)(b):d(b);if(!r.interrupt||b===49)return l.enter("listItemPrefix"),l.enter("listItemValue"),p(b)}return a(b)}function p(b){return ec(b)&&++f<10?(l.consume(b),p):(!r.interrupt||f<2)&&(r.containerState.marker?b===r.containerState.marker:b===41||b===46)?(l.exit("listItemValue"),d(b)):a(b)}function d(b){return l.enter("listItemMarker"),l.consume(b),l.exit("listItemMarker"),r.containerState.marker=r.containerState.marker||b,l.check(Ca,r.interrupt?a:_,l.attempt(c0,E,y))}function _(b){return r.containerState.initialBlankLine=!0,m++,E(b)}function y(b){return kn(b)?(l.enter("listItemPrefixWhitespace"),l.consume(b),l.exit("listItemPrefixWhitespace"),E):a(b)}function E(b){return r.containerState.size=m+r.sliceSerialize(l.exit("listItemPrefix"),!0).length,u(b)}}function d0(l,u,a){const r=this;return r.containerState._closeFlow=void 0,l.check(Ca,c,m);function c(h){return r.containerState.furtherBlankLines=r.containerState.furtherBlankLines||r.containerState.initialBlankLine,Cn(l,u,"listItemIndent",r.containerState.size+1)(h)}function m(h){return r.containerState.furtherBlankLines||!kn(h)?(r.containerState.furtherBlankLines=void 0,r.containerState.initialBlankLine=void 0,f(h)):(r.containerState.furtherBlankLines=void 0,r.containerState.initialBlankLine=void 0,l.attempt(f0,u,f)(h))}function f(h){return r.containerState._closeFlow=!0,r.interrupt=void 0,Cn(l,l.attempt(we,u,a),"linePrefix",r.parser.constructs.disable.null.includes("codeIndented")?void 0:4)(h)}}function h0(l,u,a){const r=this;return Cn(l,c,"listItemIndent",r.containerState.size+1);function c(m){const f=r.events[r.events.length-1];return f&&f[1].type==="listItemIndent"&&f[2].sliceSerialize(f[1],!0).length===r.containerState.size?u(m):a(m)}}function p0(l){l.exit(this.containerState.type)}function g0(l,u,a){const r=this;return Cn(l,c,"listItemPrefixWhitespace",r.parser.constructs.disable.null.includes("codeIndented")?void 0:5);function c(m){const f=r.events[r.events.length-1];return!kn(m)&&f&&f[1].type==="listItemPrefixWhitespace"?u(m):a(m)}}const $h={name:"setextUnderline",resolveTo:y0,tokenize:_0};function y0(l,u){let a=l.length,r,c,m;for(;a--;)if(l[a][0]==="enter"){if(l[a][1].type==="content"){r=a;break}l[a][1].type==="paragraph"&&(c=a)}else l[a][1].type==="content"&&l.splice(a,1),!m&&l[a][1].type==="definition"&&(m=a);const f={type:"setextHeading",start:{...l[r][1].start},end:{...l[l.length-1][1].end}};return l[c][1].type="setextHeadingText",m?(l.splice(c,0,["enter",f,u]),l.splice(m+1,0,["exit",l[r][1],u]),l[r][1].end={...l[m][1].end}):l[r][1]=f,l.push(["exit",f,u]),l}function _0(l,u,a){const r=this;let c;return m;function m(d){let _=r.events.length,y;for(;_--;)if(r.events[_][1].type!=="lineEnding"&&r.events[_][1].type!=="linePrefix"&&r.events[_][1].type!=="content"){y=r.events[_][1].type==="paragraph";break}return!r.parser.lazy[r.now().line]&&(r.interrupt||y)?(l.enter("setextHeadingLine"),c=d,f(d)):a(d)}function f(d){return l.enter("setextHeadingLineSequence"),h(d)}function h(d){return d===c?(l.consume(d),h):(l.exit("setextHeadingLineSequence"),kn(d)?Cn(l,p,"lineSuffix")(d):p(d))}function p(d){return d===null||dn(d)?(l.exit("setextHeadingLine"),u(d)):a(d)}}const v0={tokenize:b0};function b0(l){const u=this,a=l.attempt(Ca,r,l.attempt(this.parser.constructs.flowInitial,c,Cn(l,l.attempt(this.parser.constructs.flow,c,l.attempt(kv,c)),"linePrefix")));return a;function r(m){if(m===null){l.consume(m);return}return l.enter("lineEndingBlank"),l.consume(m),l.exit("lineEndingBlank"),u.currentConstruct=void 0,a}function c(m){if(m===null){l.consume(m);return}return l.enter("lineEnding"),l.consume(m),l.exit("lineEnding"),u.currentConstruct=void 0,a}}const E0={resolveAll:Jp()},x0=Kp("string"),T0=Kp("text");function Kp(l){return{resolveAll:Jp(l==="text"?S0:void 0),tokenize:u};function u(a){const r=this,c=this.parser.constructs[l],m=a.attempt(c,f,h);return f;function f(_){return d(_)?m(_):h(_)}function h(_){if(_===null){a.consume(_);return}return a.enter("data"),a.consume(_),p}function p(_){return d(_)?(a.exit("data"),m(_)):(a.consume(_),p)}function d(_){if(_===null)return!0;const y=c[_];let E=-1;if(y)for(;++E<y.length;){const b=y[E];if(!b.previous||b.previous.call(r,r.previous))return!0}return!1}}}function Jp(l){return u;function u(a,r){let c=-1,m;for(;++c<=a.length;)m===void 0?a[c]&&a[c][1].type==="data"&&(m=c,c++):(!a[c]||a[c][1].type!=="data")&&(c!==m+2&&(a[m][1].end=a[c-1][1].end,a.splice(m+2,c-m-2),c=m+2),m=void 0);return l?l(a,r):a}}function S0(l,u){let a=0;for(;++a<=l.length;)if((a===l.length||l[a][1].type==="lineEnding")&&l[a-1][1].type==="data"){const r=l[a-1][1],c=u.sliceStream(r);let m=c.length,f=-1,h=0,p;for(;m--;){const d=c[m];if(typeof d=="string"){for(f=d.length;d.charCodeAt(f-1)===32;)h++,f--;if(f)break;f=-1}else if(d===-2)p=!0,h++;else if(d!==-1){m++;break}}if(u._contentTypeTextTrailing&&a===l.length&&(h=0),h){const d={type:a===l.length||p||h<2?"lineSuffix":"hardBreakTrailing",start:{_bufferIndex:m?f:r.start._bufferIndex+f,_index:r.start._index+m,line:r.end.line,column:r.end.column-h,offset:r.end.offset-h},end:{...r.end}};r.end={...d.start},r.start.offset===r.end.offset?Object.assign(r,d):(l.splice(a,0,["enter",d,u],["exit",d,u]),a+=2)}a++}return l}const k0={42:we,43:we,45:we,48:we,49:we,50:we,51:we,52:we,53:we,54:we,55:we,56:we,57:we,62:jp},A0={91:Cv},z0={[-2]:Bo,[-1]:Bo,32:Bo},R0={35:Uv,42:er,45:[$h,er],60:Xv,61:$h,95:er,96:Jh,126:Jh},w0={38:Vp,92:qp},C0={[-5]:Go,[-4]:Go,[-3]:Go,33:i0,38:Vp,42:tc,60:[uv,Fv],91:u0,92:[Mv,qp],93:yc,95:tc,96:vv},N0={null:[tc,E0]},D0={null:[42,95]},O0={null:[]},M0=Object.freeze(Object.defineProperty({__proto__:null,attentionMarkers:D0,contentInitial:A0,disable:O0,document:k0,flow:R0,flowInitial:z0,insideSpan:N0,string:w0,text:C0},Symbol.toStringTag,{value:"Module"}));function L0(l,u,a){let r={_bufferIndex:-1,_index:0,line:a&&a.line||1,column:a&&a.column||1,offset:a&&a.offset||0};const c={},m=[];let f=[],h=[];const p={attempt:D(mn),check:D(B),consume:F,enter:q,exit:on,interrupt:D(B,{interrupt:!0})},d={code:null,containerState:{},defineSkip:I,events:[],now:z,parser:l,previous:null,sliceSerialize:E,sliceStream:b,write:y};let _=u.tokenize.call(d,p);return u.resolveAll&&m.push(u),d;function y(nn){return f=$e(f,nn),Y(),f[f.length-1]!==null?[]:(K(u,0),d.events=sr(m,d.events,d),d.events)}function E(nn,P){return B0(b(nn),P)}function b(nn){return U0(f,nn)}function z(){const{_bufferIndex:nn,_index:P,line:un,column:ln,offset:W}=r;return{_bufferIndex:nn,_index:P,line:un,column:ln,offset:W}}function I(nn){c[nn.line]=nn.column,w()}function Y(){let nn;for(;r._index<f.length;){const P=f[r._index];if(typeof P=="string")for(nn=r._index,r._bufferIndex<0&&(r._bufferIndex=0);r._index===nn&&r._bufferIndex<P.length;)O(P.charCodeAt(r._bufferIndex));else O(P)}}function O(nn){_=_(nn)}function F(nn){dn(nn)?(r.line++,r.column=1,r.offset+=nn===-3?2:1,w()):nn!==-1&&(r.column++,r.offset++),r._bufferIndex<0?r._index++:(r._bufferIndex++,r._bufferIndex===f[r._index].length&&(r._bufferIndex=-1,r._index++)),d.previous=nn}function q(nn,P){const un=P||{};return un.type=nn,un.start=z(),d.events.push(["enter",un,d]),h.push(un),un}function on(nn){const P=h.pop();return P.end=z(),d.events.push(["exit",P,d]),P}function mn(nn,P){K(nn,P.from)}function B(nn,P){P.restore()}function D(nn,P){return un;function un(ln,W,L){let Q,sn,En,T;return Array.isArray(ln)?X(ln):"tokenize"in ln?X([ln]):k(ln);function k(cn){return An;function An(Fn){const Bn=Fn!==null&&cn[Fn],He=Fn!==null&&cn.null,ct=[...Array.isArray(Bn)?Bn:Bn?[Bn]:[],...Array.isArray(He)?He:He?[He]:[]];return X(ct)(Fn)}}function X(cn){return Q=cn,sn=0,cn.length===0?L:x(cn[sn])}function x(cn){return An;function An(Fn){return T=tn(),En=cn,cn.partial||(d.currentConstruct=cn),cn.name&&d.parser.constructs.disable.null.includes(cn.name)?pn():cn.tokenize.call(P?Object.assign(Object.create(d),P):d,p,en,pn)(Fn)}}function en(cn){return nn(En,T),W}function pn(cn){return T.restore(),++sn<Q.length?x(Q[sn]):L}}}function K(nn,P){nn.resolveAll&&!m.includes(nn)&&m.push(nn),nn.resolve&&Xe(d.events,P,d.events.length-P,nn.resolve(d.events.slice(P),d)),nn.resolveTo&&(d.events=nn.resolveTo(d.events,d))}function tn(){const nn=z(),P=d.previous,un=d.currentConstruct,ln=d.events.length,W=Array.from(h);return{from:ln,restore:L};function L(){r=nn,d.previous=P,d.currentConstruct=un,d.events.length=ln,h=W,w()}}function w(){r.line in c&&r.column<2&&(r.column=c[r.line],r.offset+=c[r.line]-1)}}function U0(l,u){const a=u.start._index,r=u.start._bufferIndex,c=u.end._index,m=u.end._bufferIndex;let f;if(a===c)f=[l[a].slice(r,m)];else{if(f=l.slice(a,c),r>-1){const h=f[0];typeof h=="string"?f[0]=h.slice(r):f.shift()}m>0&&f.push(l[c].slice(0,m))}return f}function B0(l,u){let a=-1;const r=[];let c;for(;++a<l.length;){const m=l[a];let f;if(typeof m=="string")f=m;else switch(m){case-5:{f="\r";break}case-4:{f=`
`;break}case-3:{f=`\r
`;break}case-2:{f=u?" ":"	";break}case-1:{if(!u&&c)continue;f=" ";break}default:f=String.fromCharCode(m)}c=m===-2,r.push(f)}return r.join("")}function G0(l){const r={constructs:Xp([M0,...(l||{}).extensions||[]]),content:c(P1),defined:[],document:c(ev),flow:c(v0),lazy:{},string:c(x0),text:c(T0)};return r;function c(m){return f;function f(h){return L0(r,m,h)}}}function I0(l){for(;!Yp(l););return l}const Ph=/[\0\t\n\r]/g;function X0(){let l=1,u="",a=!0,r;return c;function c(m,f,h){const p=[];let d,_,y,E,b;for(m=u+(typeof m=="string"?m.toString():new TextDecoder(f||void 0).decode(m)),y=0,u="",a&&(m.charCodeAt(0)===65279&&y++,a=void 0);y<m.length;){if(Ph.lastIndex=y,d=Ph.exec(m),E=d&&d.index!==void 0?d.index:m.length,b=m.charCodeAt(E),!d){u=m.slice(y);break}if(b===10&&y===E&&r)p.push(-3),r=void 0;else switch(r&&(p.push(-5),r=void 0),y<E&&(p.push(m.slice(y,E)),l+=E-y),b){case 0:{p.push(65533),l++;break}case 9:{for(_=Math.ceil(l/4)*4,p.push(-2);l++<_;)p.push(-1);break}case 10:{p.push(-4),l=1;break}default:r=!0,l=1}y=E+1}return h&&(r&&p.push(-5),u&&p.push(u),p.push(null)),p}}const H0=/\\([!-/:-@[-`{-~])|&(#(?:\d{1,7}|x[\da-f]{1,6})|[\da-z]{1,31});/gi;function j0(l){return l.replace(H0,q0)}function q0(l,u,a){if(u)return u;if(a.charCodeAt(0)===35){const c=a.charCodeAt(1),m=c===120||c===88;return Hp(a.slice(m?2:1),m?16:10)}return gc(a)||l}const Wp={}.hasOwnProperty;function V0(l,u,a){return u&&typeof u=="object"&&(a=u,u=void 0),Y0(a)(I0(G0(a).document().write(X0()(l,u,!0))))}function Y0(l){const u={transforms:[],canContainEols:["emphasis","fragment","heading","paragraph","strong"],enter:{autolink:m(Rl),autolinkProtocol:tn,autolinkEmail:tn,atxHeading:m(Al),blockQuote:m(He),characterEscape:tn,characterReference:tn,codeFenced:m(ct),codeFencedFenceInfo:f,codeFencedFenceMeta:f,codeIndented:m(ct,f),codeText:m(Ti,f),codeTextData:tn,data:tn,codeFlowValue:tn,definition:m(Da),definitionDestinationString:f,definitionLabelString:f,definitionTitleString:f,emphasis:m(ft),hardBreakEscape:m(zl),hardBreakTrailing:m(zl),htmlFlow:m(Oa,f),htmlFlowData:tn,htmlText:m(Oa,f),htmlTextData:tn,image:m(Ma),label:f,link:m(Rl),listItem:m(Si),listItemValue:E,listOrdered:m(wl,y),listUnordered:m(wl),paragraph:m(mr),reference:x,referenceString:f,resourceDestinationString:f,resourceTitleString:f,setextHeading:m(Al),strong:m(dr),thematicBreak:m(hr)},exit:{atxHeading:p(),atxHeadingSequence:mn,autolink:p(),autolinkEmail:Bn,autolinkProtocol:Fn,blockQuote:p(),characterEscapeValue:w,characterReferenceMarkerHexadecimal:pn,characterReferenceMarkerNumeric:pn,characterReferenceValue:cn,characterReference:An,codeFenced:p(Y),codeFencedFence:I,codeFencedFenceInfo:b,codeFencedFenceMeta:z,codeFlowValue:w,codeIndented:p(O),codeText:p(W),codeTextData:w,data:w,definition:p(),definitionDestinationString:on,definitionLabelString:F,definitionTitleString:q,emphasis:p(),hardBreakEscape:p(P),hardBreakTrailing:p(P),htmlFlow:p(un),htmlFlowData:w,htmlText:p(ln),htmlTextData:w,image:p(Q),label:En,labelText:sn,lineEnding:nn,link:p(L),listItem:p(),listOrdered:p(),listUnordered:p(),paragraph:p(),referenceString:en,resourceDestinationString:T,resourceTitleString:k,resource:X,setextHeading:p(K),setextHeadingLineSequence:D,setextHeadingText:B,strong:p(),thematicBreak:p()}};$p(u,(l||{}).mdastExtensions||[]);const a={};return r;function r(H){let $={type:"root",children:[]};const gn={stack:[$],tokenStack:[],config:u,enter:h,exit:d,buffer:f,resume:_,data:a},xn=[];let Mn=-1;for(;++Mn<H.length;)if(H[Mn][1].type==="listOrdered"||H[Mn][1].type==="listUnordered")if(H[Mn][0]==="enter")xn.push(Mn);else{const Ne=xn.pop();Mn=c(H,Ne,Mn)}for(Mn=-1;++Mn<H.length;){const Ne=u[H[Mn][0]];Wp.call(Ne,H[Mn][1].type)&&Ne[H[Mn][1].type].call(Object.assign({sliceSerialize:H[Mn][2].sliceSerialize},gn),H[Mn][1])}if(gn.tokenStack.length>0){const Ne=gn.tokenStack[gn.tokenStack.length-1];(Ne[1]||np).call(gn,void 0,Ne[0])}for($.position={start:ll(H.length>0?H[0][1].start:{line:1,column:1,offset:0}),end:ll(H.length>0?H[H.length-2][1].end:{line:1,column:1,offset:0})},Mn=-1;++Mn<u.transforms.length;)$=u.transforms[Mn]($)||$;return $}function c(H,$,gn){let xn=$-1,Mn=-1,Ne=!1,mt,_e,ie,Ee;for(;++xn<=gn;){const Hn=H[xn];switch(Hn[1].type){case"listUnordered":case"listOrdered":case"blockQuote":{Hn[0]==="enter"?Mn++:Mn--,Ee=void 0;break}case"lineEndingBlank":{Hn[0]==="enter"&&(mt&&!Ee&&!Mn&&!ie&&(ie=xn),Ee=void 0);break}case"linePrefix":case"listItemValue":case"listItemMarker":case"listItemPrefix":case"listItemPrefixWhitespace":break;default:Ee=void 0}if(!Mn&&Hn[0]==="enter"&&Hn[1].type==="listItemPrefix"||Mn===-1&&Hn[0]==="exit"&&(Hn[1].type==="listUnordered"||Hn[1].type==="listOrdered")){if(mt){let Dt=xn;for(_e=void 0;Dt--;){const Pe=H[Dt];if(Pe[1].type==="lineEnding"||Pe[1].type==="lineEndingBlank"){if(Pe[0]==="exit")continue;_e&&(H[_e][1].type="lineEndingBlank",Ne=!0),Pe[1].type="lineEnding",_e=Dt}else if(!(Pe[1].type==="linePrefix"||Pe[1].type==="blockQuotePrefix"||Pe[1].type==="blockQuotePrefixWhitespace"||Pe[1].type==="blockQuoteMarker"||Pe[1].type==="listItemIndent"))break}ie&&(!_e||ie<_e)&&(mt._spread=!0),mt.end=Object.assign({},_e?H[_e][1].start:Hn[1].end),H.splice(_e||xn,0,["exit",mt,Hn[2]]),xn++,gn++}if(Hn[1].type==="listItemPrefix"){const Dt={type:"listItem",_spread:!1,start:Object.assign({},Hn[1].start),end:void 0};mt=Dt,H.splice(xn,0,["enter",Dt,Hn[2]]),xn++,gn++,ie=void 0,Ee=!0}}}return H[$][1]._spread=Ne,gn}function m(H,$){return gn;function gn(xn){h.call(this,H(xn),xn),$&&$.call(this,xn)}}function f(){this.stack.push({type:"fragment",children:[]})}function h(H,$,gn){this.stack[this.stack.length-1].children.push(H),this.stack.push(H),this.tokenStack.push([$,gn||void 0]),H.position={start:ll($.start),end:void 0}}function p(H){return $;function $(gn){H&&H.call(this,gn),d.call(this,gn)}}function d(H,$){const gn=this.stack.pop(),xn=this.tokenStack.pop();if(xn)xn[0].type!==H.type&&($?$.call(this,H,xn[0]):(xn[1]||np).call(this,H,xn[0]));else throw new Error("Cannot close `"+H.type+"` ("+Sa({start:H.start,end:H.end})+"): it’s not open");gn.position.end=ll(H.end)}function _(){return pc(this.stack.pop())}function y(){this.data.expectingFirstListItemValue=!0}function E(H){if(this.data.expectingFirstListItemValue){const $=this.stack[this.stack.length-2];$.start=Number.parseInt(this.sliceSerialize(H),10),this.data.expectingFirstListItemValue=void 0}}function b(){const H=this.resume(),$=this.stack[this.stack.length-1];$.lang=H}function z(){const H=this.resume(),$=this.stack[this.stack.length-1];$.meta=H}function I(){this.data.flowCodeInside||(this.buffer(),this.data.flowCodeInside=!0)}function Y(){const H=this.resume(),$=this.stack[this.stack.length-1];$.value=H.replace(/^(\r?\n|\r)|(\r?\n|\r)$/g,""),this.data.flowCodeInside=void 0}function O(){const H=this.resume(),$=this.stack[this.stack.length-1];$.value=H.replace(/(\r?\n|\r)$/g,"")}function F(H){const $=this.resume(),gn=this.stack[this.stack.length-1];gn.label=$,gn.identifier=lt(this.sliceSerialize(H)).toLowerCase()}function q(){const H=this.resume(),$=this.stack[this.stack.length-1];$.title=H}function on(){const H=this.resume(),$=this.stack[this.stack.length-1];$.url=H}function mn(H){const $=this.stack[this.stack.length-1];if(!$.depth){const gn=this.sliceSerialize(H).length;$.depth=gn}}function B(){this.data.setextHeadingSlurpLineEnding=!0}function D(H){const $=this.stack[this.stack.length-1];$.depth=this.sliceSerialize(H).codePointAt(0)===61?1:2}function K(){this.data.setextHeadingSlurpLineEnding=void 0}function tn(H){const gn=this.stack[this.stack.length-1].children;let xn=gn[gn.length-1];(!xn||xn.type!=="text")&&(xn=ye(),xn.position={start:ll(H.start),end:void 0},gn.push(xn)),this.stack.push(xn)}function w(H){const $=this.stack.pop();$.value+=this.sliceSerialize(H),$.position.end=ll(H.end)}function nn(H){const $=this.stack[this.stack.length-1];if(this.data.atHardBreak){const gn=$.children[$.children.length-1];gn.position.end=ll(H.end),this.data.atHardBreak=void 0;return}!this.data.setextHeadingSlurpLineEnding&&u.canContainEols.includes($.type)&&(tn.call(this,H),w.call(this,H))}function P(){this.data.atHardBreak=!0}function un(){const H=this.resume(),$=this.stack[this.stack.length-1];$.value=H}function ln(){const H=this.resume(),$=this.stack[this.stack.length-1];$.value=H}function W(){const H=this.resume(),$=this.stack[this.stack.length-1];$.value=H}function L(){const H=this.stack[this.stack.length-1];if(this.data.inReference){const $=this.data.referenceType||"shortcut";H.type+="Reference",H.referenceType=$,delete H.url,delete H.title}else delete H.identifier,delete H.label;this.data.referenceType=void 0}function Q(){const H=this.stack[this.stack.length-1];if(this.data.inReference){const $=this.data.referenceType||"shortcut";H.type+="Reference",H.referenceType=$,delete H.url,delete H.title}else delete H.identifier,delete H.label;this.data.referenceType=void 0}function sn(H){const $=this.sliceSerialize(H),gn=this.stack[this.stack.length-2];gn.label=j0($),gn.identifier=lt($).toLowerCase()}function En(){const H=this.stack[this.stack.length-1],$=this.resume(),gn=this.stack[this.stack.length-1];if(this.data.inReference=!0,gn.type==="link"){const xn=H.children;gn.children=xn}else gn.alt=$}function T(){const H=this.resume(),$=this.stack[this.stack.length-1];$.url=H}function k(){const H=this.resume(),$=this.stack[this.stack.length-1];$.title=H}function X(){this.data.inReference=void 0}function x(){this.data.referenceType="collapsed"}function en(H){const $=this.resume(),gn=this.stack[this.stack.length-1];gn.label=$,gn.identifier=lt(this.sliceSerialize(H)).toLowerCase(),this.data.referenceType="full"}function pn(H){this.data.characterReferenceType=H.type}function cn(H){const $=this.sliceSerialize(H),gn=this.data.characterReferenceType;let xn;gn?(xn=Hp($,gn==="characterReferenceMarkerNumeric"?10:16),this.data.characterReferenceType=void 0):xn=gc($);const Mn=this.stack[this.stack.length-1];Mn.value+=xn}function An(H){const $=this.stack.pop();$.position.end=ll(H.end)}function Fn(H){w.call(this,H);const $=this.stack[this.stack.length-1];$.url=this.sliceSerialize(H)}function Bn(H){w.call(this,H);const $=this.stack[this.stack.length-1];$.url="mailto:"+this.sliceSerialize(H)}function He(){return{type:"blockquote",children:[]}}function ct(){return{type:"code",lang:null,meta:null,value:""}}function Ti(){return{type:"inlineCode",value:""}}function Da(){return{type:"definition",identifier:"",label:null,title:null,url:""}}function ft(){return{type:"emphasis",children:[]}}function Al(){return{type:"heading",depth:0,children:[]}}function zl(){return{type:"break"}}function Oa(){return{type:"html",value:""}}function Ma(){return{type:"image",title:null,url:"",alt:null}}function Rl(){return{type:"link",title:null,url:"",children:[]}}function wl(H){return{type:"list",ordered:H.type==="listOrdered",start:null,spread:H._spread,children:[]}}function Si(H){return{type:"listItem",spread:H._spread,checked:null,children:[]}}function mr(){return{type:"paragraph",children:[]}}function dr(){return{type:"strong",children:[]}}function ye(){return{type:"text",value:""}}function hr(){return{type:"thematicBreak"}}}function ll(l){return{line:l.line,column:l.column,offset:l.offset}}function $p(l,u){let a=-1;for(;++a<u.length;){const r=u[a];Array.isArray(r)?$p(l,r):Q0(l,r)}}function Q0(l,u){let a;for(a in u)if(Wp.call(u,a))switch(a){case"canContainEols":{const r=u[a];r&&l[a].push(...r);break}case"transforms":{const r=u[a];r&&l[a].push(...r);break}case"enter":case"exit":{const r=u[a];r&&Object.assign(l[a],r);break}}}function np(l,u){throw l?new Error("Cannot close `"+l.type+"` ("+Sa({start:l.start,end:l.end})+"): a different token (`"+u.type+"`, "+Sa({start:u.start,end:u.end})+") is open"):new Error("Cannot close document, a token (`"+u.type+"`, "+Sa({start:u.start,end:u.end})+") is still open")}function F0(l){const u=this;u.parser=a;function a(r){return V0(r,{...u.data("settings"),...l,extensions:u.data("micromarkExtensions")||[],mdastExtensions:u.data("fromMarkdownExtensions")||[]})}}function Z0(l,u){const a={type:"element",tagName:"blockquote",properties:{},children:l.wrap(l.all(u),!0)};return l.patch(u,a),l.applyData(u,a)}function K0(l,u){const a={type:"element",tagName:"br",properties:{},children:[]};return l.patch(u,a),[l.applyData(u,a),{type:"text",value:`
`}]}function J0(l,u){const a=u.value?u.value+`
`:"",r={},c=u.lang?u.lang.split(/\s+/):[];c.length>0&&(r.className=["language-"+c[0]]);let m={type:"element",tagName:"code",properties:r,children:[{type:"text",value:a}]};return u.meta&&(m.data={meta:u.meta}),l.patch(u,m),m=l.applyData(u,m),m={type:"element",tagName:"pre",properties:{},children:[m]},l.patch(u,m),m}function W0(l,u){const a={type:"element",tagName:"del",properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}function $0(l,u){const a={type:"element",tagName:"em",properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}function P0(l,u){const a=typeof l.options.clobberPrefix=="string"?l.options.clobberPrefix:"user-content-",r=String(u.identifier).toUpperCase(),c=xi(r.toLowerCase()),m=l.footnoteOrder.indexOf(r);let f,h=l.footnoteCounts.get(r);h===void 0?(h=0,l.footnoteOrder.push(r),f=l.footnoteOrder.length):f=m+1,h+=1,l.footnoteCounts.set(r,h);const p={type:"element",tagName:"a",properties:{href:"#"+a+"fn-"+c,id:a+"fnref-"+c+(h>1?"-"+h:""),dataFootnoteRef:!0,ariaDescribedBy:["footnote-label"]},children:[{type:"text",value:String(f)}]};l.patch(u,p);const d={type:"element",tagName:"sup",properties:{},children:[p]};return l.patch(u,d),l.applyData(u,d)}function nb(l,u){const a={type:"element",tagName:"h"+u.depth,properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}function eb(l,u){if(l.options.allowDangerousHtml){const a={type:"raw",value:u.value};return l.patch(u,a),l.applyData(u,a)}}function Pp(l,u){const a=u.referenceType;let r="]";if(a==="collapsed"?r+="[]":a==="full"&&(r+="["+(u.label||u.identifier)+"]"),u.type==="imageReference")return[{type:"text",value:"!["+u.alt+r}];const c=l.all(u),m=c[0];m&&m.type==="text"?m.value="["+m.value:c.unshift({type:"text",value:"["});const f=c[c.length-1];return f&&f.type==="text"?f.value+=r:c.push({type:"text",value:r}),c}function tb(l,u){const a=String(u.identifier).toUpperCase(),r=l.definitionById.get(a);if(!r)return Pp(l,u);const c={src:xi(r.url||""),alt:u.alt};r.title!==null&&r.title!==void 0&&(c.title=r.title);const m={type:"element",tagName:"img",properties:c,children:[]};return l.patch(u,m),l.applyData(u,m)}function lb(l,u){const a={src:xi(u.url)};u.alt!==null&&u.alt!==void 0&&(a.alt=u.alt),u.title!==null&&u.title!==void 0&&(a.title=u.title);const r={type:"element",tagName:"img",properties:a,children:[]};return l.patch(u,r),l.applyData(u,r)}function ib(l,u){const a={type:"text",value:u.value.replace(/\r?\n|\r/g," ")};l.patch(u,a);const r={type:"element",tagName:"code",properties:{},children:[a]};return l.patch(u,r),l.applyData(u,r)}function ab(l,u){const a=String(u.identifier).toUpperCase(),r=l.definitionById.get(a);if(!r)return Pp(l,u);const c={href:xi(r.url||"")};r.title!==null&&r.title!==void 0&&(c.title=r.title);const m={type:"element",tagName:"a",properties:c,children:l.all(u)};return l.patch(u,m),l.applyData(u,m)}function ub(l,u){const a={href:xi(u.url)};u.title!==null&&u.title!==void 0&&(a.title=u.title);const r={type:"element",tagName:"a",properties:a,children:l.all(u)};return l.patch(u,r),l.applyData(u,r)}function rb(l,u,a){const r=l.all(u),c=a?sb(a):ng(u),m={},f=[];if(typeof u.checked=="boolean"){const _=r[0];let y;_&&_.type==="element"&&_.tagName==="p"?y=_:(y={type:"element",tagName:"p",properties:{},children:[]},r.unshift(y)),y.children.length>0&&y.children.unshift({type:"text",value:" "}),y.children.unshift({type:"element",tagName:"input",properties:{type:"checkbox",checked:u.checked,disabled:!0},children:[]}),m.className=["task-list-item"]}let h=-1;for(;++h<r.length;){const _=r[h];(c||h!==0||_.type!=="element"||_.tagName!=="p")&&f.push({type:"text",value:`
`}),_.type==="element"&&_.tagName==="p"&&!c?f.push(..._.children):f.push(_)}const p=r[r.length-1];p&&(c||p.type!=="element"||p.tagName!=="p")&&f.push({type:"text",value:`
`});const d={type:"element",tagName:"li",properties:m,children:f};return l.patch(u,d),l.applyData(u,d)}function sb(l){let u=!1;if(l.type==="list"){u=l.spread||!1;const a=l.children;let r=-1;for(;!u&&++r<a.length;)u=ng(a[r])}return u}function ng(l){const u=l.spread;return u??l.children.length>1}function ob(l,u){const a={},r=l.all(u);let c=-1;for(typeof u.start=="number"&&u.start!==1&&(a.start=u.start);++c<r.length;){const f=r[c];if(f.type==="element"&&f.tagName==="li"&&f.properties&&Array.isArray(f.properties.className)&&f.properties.className.includes("task-list-item")){a.className=["contains-task-list"];break}}const m={type:"element",tagName:u.ordered?"ol":"ul",properties:a,children:l.wrap(r,!0)};return l.patch(u,m),l.applyData(u,m)}function cb(l,u){const a={type:"element",tagName:"p",properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}function fb(l,u){const a={type:"root",children:l.wrap(l.all(u))};return l.patch(u,a),l.applyData(u,a)}function mb(l,u){const a={type:"element",tagName:"strong",properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}function db(l,u){const a=l.all(u),r=a.shift(),c=[];if(r){const f={type:"element",tagName:"thead",properties:{},children:l.wrap([r],!0)};l.patch(u.children[0],f),c.push(f)}if(a.length>0){const f={type:"element",tagName:"tbody",properties:{},children:l.wrap(a,!0)},h=fc(u.children[1]),p=Op(u.children[u.children.length-1]);h&&p&&(f.position={start:h,end:p}),c.push(f)}const m={type:"element",tagName:"table",properties:{},children:l.wrap(c,!0)};return l.patch(u,m),l.applyData(u,m)}function hb(l,u,a){const r=a?a.children:void 0,m=(r?r.indexOf(u):1)===0?"th":"td",f=a&&a.type==="table"?a.align:void 0,h=f?f.length:u.children.length;let p=-1;const d=[];for(;++p<h;){const y=u.children[p],E={},b=f?f[p]:void 0;b&&(E.align=b);let z={type:"element",tagName:m,properties:E,children:[]};y&&(z.children=l.all(y),l.patch(y,z),z=l.applyData(y,z)),d.push(z)}const _={type:"element",tagName:"tr",properties:{},children:l.wrap(d,!0)};return l.patch(u,_),l.applyData(u,_)}function pb(l,u){const a={type:"element",tagName:"td",properties:{},children:l.all(u)};return l.patch(u,a),l.applyData(u,a)}const ep=9,tp=32;function gb(l){const u=String(l),a=/\r?\n|\r/g;let r=a.exec(u),c=0;const m=[];for(;r;)m.push(lp(u.slice(c,r.index),c>0,!0),r[0]),c=r.index+r[0].length,r=a.exec(u);return m.push(lp(u.slice(c),c>0,!1)),m.join("")}function lp(l,u,a){let r=0,c=l.length;if(u){let m=l.codePointAt(r);for(;m===ep||m===tp;)r++,m=l.codePointAt(r)}if(a){let m=l.codePointAt(c-1);for(;m===ep||m===tp;)c--,m=l.codePointAt(c-1)}return c>r?l.slice(r,c):""}function yb(l,u){const a={type:"text",value:gb(String(u.value))};return l.patch(u,a),l.applyData(u,a)}function _b(l,u){const a={type:"element",tagName:"hr",properties:{},children:[]};return l.patch(u,a),l.applyData(u,a)}const vb={blockquote:Z0,break:K0,code:J0,delete:W0,emphasis:$0,footnoteReference:P0,heading:nb,html:eb,imageReference:tb,image:lb,inlineCode:ib,linkReference:ab,link:ub,listItem:rb,list:ob,paragraph:cb,root:fb,strong:mb,table:db,tableCell:pb,tableRow:hb,text:yb,thematicBreak:_b,toml:Wu,yaml:Wu,definition:Wu,footnoteDefinition:Wu};function Wu(){}const eg=-1,or=0,Aa=1,lr=2,_c=3,vc=4,bc=5,Ec=6,tg=7,lg=8,ip=typeof self=="object"?self:globalThis,bb=(l,u)=>{const a=(c,m)=>(l.set(m,c),c),r=c=>{if(l.has(c))return l.get(c);const[m,f]=u[c];switch(m){case or:case eg:return a(f,c);case Aa:{const h=a([],c);for(const p of f)h.push(r(p));return h}case lr:{const h=a({},c);for(const[p,d]of f)h[r(p)]=r(d);return h}case _c:return a(new Date(f),c);case vc:{const{source:h,flags:p}=f;return a(new RegExp(h,p),c)}case bc:{const h=a(new Map,c);for(const[p,d]of f)h.set(r(p),r(d));return h}case Ec:{const h=a(new Set,c);for(const p of f)h.add(r(p));return h}case tg:{const{name:h,message:p}=f;return a(new ip[h](p),c)}case lg:return a(BigInt(f),c);case"BigInt":return a(Object(BigInt(f)),c);case"ArrayBuffer":return a(new Uint8Array(f).buffer,f);case"DataView":{const{buffer:h}=new Uint8Array(f);return a(new DataView(h),f)}}return a(new ip[m](f),c)};return r},ap=l=>bb(new Map,l)(0),pi="",{toString:Eb}={},{keys:xb}=Object,Ea=l=>{const u=typeof l;if(u!=="object"||!l)return[or,u];const a=Eb.call(l).slice(8,-1);switch(a){case"Array":return[Aa,pi];case"Object":return[lr,pi];case"Date":return[_c,pi];case"RegExp":return[vc,pi];case"Map":return[bc,pi];case"Set":return[Ec,pi];case"DataView":return[Aa,a]}return a.includes("Array")?[Aa,a]:a.includes("Error")?[tg,a]:[lr,a]},$u=([l,u])=>l===or&&(u==="function"||u==="symbol"),Tb=(l,u,a,r)=>{const c=(f,h)=>{const p=r.push(f)-1;return a.set(h,p),p},m=f=>{if(a.has(f))return a.get(f);let[h,p]=Ea(f);switch(h){case or:{let _=f;switch(p){case"bigint":h=lg,_=f.toString();break;case"function":case"symbol":if(l)throw new TypeError("unable to serialize "+p);_=null;break;case"undefined":return c([eg],f)}return c([h,_],f)}case Aa:{if(p){let E=f;return p==="DataView"?E=new Uint8Array(f.buffer):p==="ArrayBuffer"&&(E=new Uint8Array(f)),c([p,[...E]],f)}const _=[],y=c([h,_],f);for(const E of f)_.push(m(E));return y}case lr:{if(p)switch(p){case"BigInt":return c([p,f.toString()],f);case"Boolean":case"Number":case"String":return c([p,f.valueOf()],f)}if(u&&"toJSON"in f)return m(f.toJSON());const _=[],y=c([h,_],f);for(const E of xb(f))(l||!$u(Ea(f[E])))&&_.push([m(E),m(f[E])]);return y}case _c:return c([h,f.toISOString()],f);case vc:{const{source:_,flags:y}=f;return c([h,{source:_,flags:y}],f)}case bc:{const _=[],y=c([h,_],f);for(const[E,b]of f)(l||!($u(Ea(E))||$u(Ea(b))))&&_.push([m(E),m(b)]);return y}case Ec:{const _=[],y=c([h,_],f);for(const E of f)(l||!$u(Ea(E)))&&_.push(m(E));return y}}const{message:d}=f;return c([h,{name:p,message:d}],f)};return m},up=(l,{json:u,lossy:a}={})=>{const r=[];return Tb(!(u||a),!!u,new Map,r)(l),r},ir=typeof structuredClone=="function"?(l,u)=>u&&("json"in u||"lossy"in u)?ap(up(l,u)):structuredClone(l):(l,u)=>ap(up(l,u));function Sb(l,u){const a=[{type:"text",value:"↩"}];return u>1&&a.push({type:"element",tagName:"sup",properties:{},children:[{type:"text",value:String(u)}]}),a}function kb(l,u){return"Back to reference "+(l+1)+(u>1?"-"+u:"")}function Ab(l){const u=typeof l.options.clobberPrefix=="string"?l.options.clobberPrefix:"user-content-",a=l.options.footnoteBackContent||Sb,r=l.options.footnoteBackLabel||kb,c=l.options.footnoteLabel||"Footnotes",m=l.options.footnoteLabelTagName||"h2",f=l.options.footnoteLabelProperties||{className:["sr-only"]},h=[];let p=-1;for(;++p<l.footnoteOrder.length;){const d=l.footnoteById.get(l.footnoteOrder[p]);if(!d)continue;const _=l.all(d),y=String(d.identifier).toUpperCase(),E=xi(y.toLowerCase());let b=0;const z=[],I=l.footnoteCounts.get(y);for(;I!==void 0&&++b<=I;){z.length>0&&z.push({type:"text",value:" "});let F=typeof a=="string"?a:a(p,b);typeof F=="string"&&(F={type:"text",value:F}),z.push({type:"element",tagName:"a",properties:{href:"#"+u+"fnref-"+E+(b>1?"-"+b:""),dataFootnoteBackref:"",ariaLabel:typeof r=="string"?r:r(p,b),className:["data-footnote-backref"]},children:Array.isArray(F)?F:[F]})}const Y=_[_.length-1];if(Y&&Y.type==="element"&&Y.tagName==="p"){const F=Y.children[Y.children.length-1];F&&F.type==="text"?F.value+=" ":Y.children.push({type:"text",value:" "}),Y.children.push(...z)}else _.push(...z);const O={type:"element",tagName:"li",properties:{id:u+"fn-"+E},children:l.wrap(_,!0)};l.patch(d,O),h.push(O)}if(h.length!==0)return{type:"element",tagName:"section",properties:{dataFootnotes:!0,className:["footnotes"]},children:[{type:"element",tagName:m,properties:{...ir(f),id:"footnote-label"},children:[{type:"text",value:c}]},{type:"text",value:`
`},{type:"element",tagName:"ol",properties:{},children:l.wrap(h,!0)},{type:"text",value:`
`}]}}const cr=(function(l){if(l==null)return Cb;if(typeof l=="function")return fr(l);if(typeof l=="object")return Array.isArray(l)?zb(l):Rb(l);if(typeof l=="string")return wb(l);throw new Error("Expected function, string, or object as test")});function zb(l){const u=[];let a=-1;for(;++a<l.length;)u[a]=cr(l[a]);return fr(r);function r(...c){let m=-1;for(;++m<u.length;)if(u[m].apply(this,c))return!0;return!1}}function Rb(l){const u=l;return fr(a);function a(r){const c=r;let m;for(m in l)if(c[m]!==u[m])return!1;return!0}}function wb(l){return fr(u);function u(a){return a&&a.type===l}}function fr(l){return u;function u(a,r,c){return!!(Nb(a)&&l.call(this,a,typeof r=="number"?r:void 0,c||void 0))}}function Cb(){return!0}function Nb(l){return l!==null&&typeof l=="object"&&"type"in l}const ig=[],Db=!0,lc=!1,Ob="skip";function ag(l,u,a,r){let c;typeof u=="function"&&typeof a!="function"?(r=a,a=u):c=u;const m=cr(c),f=r?-1:1;h(l,void 0,[])();function h(p,d,_){const y=p&&typeof p=="object"?p:{};if(typeof y.type=="string"){const b=typeof y.tagName=="string"?y.tagName:typeof y.name=="string"?y.name:void 0;Object.defineProperty(E,"name",{value:"node ("+(p.type+(b?"<"+b+">":""))+")"})}return E;function E(){let b=ig,z,I,Y;if((!u||m(p,d,_[_.length-1]||void 0))&&(b=Mb(a(p,_)),b[0]===lc))return b;if("children"in p&&p.children){const O=p;if(O.children&&b[0]!==Ob)for(I=(r?O.children.length:-1)+f,Y=_.concat(O);I>-1&&I<O.children.length;){const F=O.children[I];if(z=h(F,I,Y)(),z[0]===lc)return z;I=typeof z[1]=="number"?z[1]:I+f}}return b}}}function Mb(l){return Array.isArray(l)?l:typeof l=="number"?[Db,l]:l==null?ig:[l]}function xc(l,u,a,r){let c,m,f;typeof u=="function"&&typeof a!="function"?(m=void 0,f=u,c=a):(m=u,f=a,c=r),ag(l,m,h,c);function h(p,d){const _=d[d.length-1],y=_?_.children.indexOf(p):void 0;return f(p,y,_)}}const ic={}.hasOwnProperty,Lb={};function Ub(l,u){const a=u||Lb,r=new Map,c=new Map,m=new Map,f={...vb,...a.handlers},h={all:d,applyData:Gb,definitionById:r,footnoteById:c,footnoteCounts:m,footnoteOrder:[],handlers:f,one:p,options:a,patch:Bb,wrap:Xb};return xc(l,function(_){if(_.type==="definition"||_.type==="footnoteDefinition"){const y=_.type==="definition"?r:c,E=String(_.identifier).toUpperCase();y.has(E)||y.set(E,_)}}),h;function p(_,y){const E=_.type,b=h.handlers[E];if(ic.call(h.handlers,E)&&b)return b(h,_,y);if(h.options.passThrough&&h.options.passThrough.includes(E)){if("children"in _){const{children:I,...Y}=_,O=ir(Y);return O.children=h.all(_),O}return ir(_)}return(h.options.unknownHandler||Ib)(h,_,y)}function d(_){const y=[];if("children"in _){const E=_.children;let b=-1;for(;++b<E.length;){const z=h.one(E[b],_);if(z){if(b&&E[b-1].type==="break"&&(!Array.isArray(z)&&z.type==="text"&&(z.value=rp(z.value)),!Array.isArray(z)&&z.type==="element")){const I=z.children[0];I&&I.type==="text"&&(I.value=rp(I.value))}Array.isArray(z)?y.push(...z):y.push(z)}}}return y}}function Bb(l,u){l.position&&(u.position=k1(l))}function Gb(l,u){let a=u;if(l&&l.data){const r=l.data.hName,c=l.data.hChildren,m=l.data.hProperties;if(typeof r=="string")if(a.type==="element")a.tagName=r;else{const f="children"in a?a.children:[a];a={type:"element",tagName:r,properties:{},children:f}}a.type==="element"&&m&&Object.assign(a.properties,ir(m)),"children"in a&&a.children&&c!==null&&c!==void 0&&(a.children=c)}return a}function Ib(l,u){const a=u.data||{},r="value"in u&&!(ic.call(a,"hProperties")||ic.call(a,"hChildren"))?{type:"text",value:u.value}:{type:"element",tagName:"div",properties:{},children:l.all(u)};return l.patch(u,r),l.applyData(u,r)}function Xb(l,u){const a=[];let r=-1;for(u&&a.push({type:"text",value:`
`});++r<l.length;)r&&a.push({type:"text",value:`
`}),a.push(l[r]);return u&&l.length>0&&a.push({type:"text",value:`
`}),a}function rp(l){let u=0,a=l.charCodeAt(u);for(;a===9||a===32;)u++,a=l.charCodeAt(u);return l.slice(u)}function sp(l,u){const a=Ub(l,u),r=a.one(l,void 0),c=Ab(a),m=Array.isArray(r)?{type:"root",children:r}:r||{type:"root",children:[]};return c&&m.children.push({type:"text",value:`
`},c),m}function Hb(l,u){return l&&"run"in l?async function(a,r){const c=sp(a,{file:r,...u});await l.run(c,r)}:function(a,r){return sp(a,{file:r,...l||u})}}function op(l){if(l)throw l}var Io,cp;function jb(){if(cp)return Io;cp=1;var l=Object.prototype.hasOwnProperty,u=Object.prototype.toString,a=Object.defineProperty,r=Object.getOwnPropertyDescriptor,c=function(d){return typeof Array.isArray=="function"?Array.isArray(d):u.call(d)==="[object Array]"},m=function(d){if(!d||u.call(d)!=="[object Object]")return!1;var _=l.call(d,"constructor"),y=d.constructor&&d.constructor.prototype&&l.call(d.constructor.prototype,"isPrototypeOf");if(d.constructor&&!_&&!y)return!1;var E;for(E in d);return typeof E>"u"||l.call(d,E)},f=function(d,_){a&&_.name==="__proto__"?a(d,_.name,{enumerable:!0,configurable:!0,value:_.newValue,writable:!0}):d[_.name]=_.newValue},h=function(d,_){if(_==="__proto__")if(l.call(d,_)){if(r)return r(d,_).value}else return;return d[_]};return Io=function p(){var d,_,y,E,b,z,I=arguments[0],Y=1,O=arguments.length,F=!1;for(typeof I=="boolean"&&(F=I,I=arguments[1]||{},Y=2),(I==null||typeof I!="object"&&typeof I!="function")&&(I={});Y<O;++Y)if(d=arguments[Y],d!=null)for(_ in d)y=h(I,_),E=h(d,_),I!==E&&(F&&E&&(m(E)||(b=c(E)))?(b?(b=!1,z=y&&c(y)?y:[]):z=y&&m(y)?y:{},f(I,{name:_,newValue:p(F,z,E)})):typeof E<"u"&&f(I,{name:_,newValue:E}));return I},Io}var qb=jb();const Xo=ur(qb);function ac(l){if(typeof l!="object"||l===null)return!1;const u=Object.getPrototypeOf(l);return(u===null||u===Object.prototype||Object.getPrototypeOf(u)===null)&&!(Symbol.toStringTag in l)&&!(Symbol.iterator in l)}function Vb(){const l=[],u={run:a,use:r};return u;function a(...c){let m=-1;const f=c.pop();if(typeof f!="function")throw new TypeError("Expected function as last argument, not "+f);h(null,...c);function h(p,...d){const _=l[++m];let y=-1;if(p){f(p);return}for(;++y<c.length;)(d[y]===null||d[y]===void 0)&&(d[y]=c[y]);c=d,_?Yb(_,h)(...d):f(null,...d)}}function r(c){if(typeof c!="function")throw new TypeError("Expected `middelware` to be a function, not "+c);return l.push(c),u}}function Yb(l,u){let a;return r;function r(...f){const h=l.length>f.length;let p;h&&f.push(c);try{p=l.apply(this,f)}catch(d){const _=d;if(h&&a)throw _;return c(_)}h||(p&&p.then&&typeof p.then=="function"?p.then(m,c):p instanceof Error?c(p):m(p))}function c(f,...h){a||(a=!0,u(f,...h))}function m(f){c(null,f)}}const st={basename:Qb,dirname:Fb,extname:Zb,join:Kb,sep:"/"};function Qb(l,u){if(u!==void 0&&typeof u!="string")throw new TypeError('"ext" argument must be a string');Na(l);let a=0,r=-1,c=l.length,m;if(u===void 0||u.length===0||u.length>l.length){for(;c--;)if(l.codePointAt(c)===47){if(m){a=c+1;break}}else r<0&&(m=!0,r=c+1);return r<0?"":l.slice(a,r)}if(u===l)return"";let f=-1,h=u.length-1;for(;c--;)if(l.codePointAt(c)===47){if(m){a=c+1;break}}else f<0&&(m=!0,f=c+1),h>-1&&(l.codePointAt(c)===u.codePointAt(h--)?h<0&&(r=c):(h=-1,r=f));return a===r?r=f:r<0&&(r=l.length),l.slice(a,r)}function Fb(l){if(Na(l),l.length===0)return".";let u=-1,a=l.length,r;for(;--a;)if(l.codePointAt(a)===47){if(r){u=a;break}}else r||(r=!0);return u<0?l.codePointAt(0)===47?"/":".":u===1&&l.codePointAt(0)===47?"//":l.slice(0,u)}function Zb(l){Na(l);let u=l.length,a=-1,r=0,c=-1,m=0,f;for(;u--;){const h=l.codePointAt(u);if(h===47){if(f){r=u+1;break}continue}a<0&&(f=!0,a=u+1),h===46?c<0?c=u:m!==1&&(m=1):c>-1&&(m=-1)}return c<0||a<0||m===0||m===1&&c===a-1&&c===r+1?"":l.slice(c,a)}function Kb(...l){let u=-1,a;for(;++u<l.length;)Na(l[u]),l[u]&&(a=a===void 0?l[u]:a+"/"+l[u]);return a===void 0?".":Jb(a)}function Jb(l){Na(l);const u=l.codePointAt(0)===47;let a=Wb(l,!u);return a.length===0&&!u&&(a="."),a.length>0&&l.codePointAt(l.length-1)===47&&(a+="/"),u?"/"+a:a}function Wb(l,u){let a="",r=0,c=-1,m=0,f=-1,h,p;for(;++f<=l.length;){if(f<l.length)h=l.codePointAt(f);else{if(h===47)break;h=47}if(h===47){if(!(c===f-1||m===1))if(c!==f-1&&m===2){if(a.length<2||r!==2||a.codePointAt(a.length-1)!==46||a.codePointAt(a.length-2)!==46){if(a.length>2){if(p=a.lastIndexOf("/"),p!==a.length-1){p<0?(a="",r=0):(a=a.slice(0,p),r=a.length-1-a.lastIndexOf("/")),c=f,m=0;continue}}else if(a.length>0){a="",r=0,c=f,m=0;continue}}u&&(a=a.length>0?a+"/..":"..",r=2)}else a.length>0?a+="/"+l.slice(c+1,f):a=l.slice(c+1,f),r=f-c-1;c=f,m=0}else h===46&&m>-1?m++:m=-1}return a}function Na(l){if(typeof l!="string")throw new TypeError("Path must be a string. Received "+JSON.stringify(l))}const $b={cwd:Pb};function Pb(){return"/"}function uc(l){return!!(l!==null&&typeof l=="object"&&"href"in l&&l.href&&"protocol"in l&&l.protocol&&l.auth===void 0)}function nE(l){if(typeof l=="string")l=new URL(l);else if(!uc(l)){const u=new TypeError('The "path" argument must be of type string or an instance of URL. Received `'+l+"`");throw u.code="ERR_INVALID_ARG_TYPE",u}if(l.protocol!=="file:"){const u=new TypeError("The URL must be of scheme file");throw u.code="ERR_INVALID_URL_SCHEME",u}return eE(l)}function eE(l){if(l.hostname!==""){const r=new TypeError('File URL host must be "localhost" or empty on darwin');throw r.code="ERR_INVALID_FILE_URL_HOST",r}const u=l.pathname;let a=-1;for(;++a<u.length;)if(u.codePointAt(a)===37&&u.codePointAt(a+1)===50){const r=u.codePointAt(a+2);if(r===70||r===102){const c=new TypeError("File URL path must not include encoded / characters");throw c.code="ERR_INVALID_FILE_URL_PATH",c}}return decodeURIComponent(u)}const Ho=["history","path","basename","stem","extname","dirname"];class ug{constructor(u){let a;u?uc(u)?a={path:u}:typeof u=="string"||tE(u)?a={value:u}:a=u:a={},this.cwd="cwd"in a?"":$b.cwd(),this.data={},this.history=[],this.messages=[],this.value,this.map,this.result,this.stored;let r=-1;for(;++r<Ho.length;){const m=Ho[r];m in a&&a[m]!==void 0&&a[m]!==null&&(this[m]=m==="history"?[...a[m]]:a[m])}let c;for(c in a)Ho.includes(c)||(this[c]=a[c])}get basename(){return typeof this.path=="string"?st.basename(this.path):void 0}set basename(u){qo(u,"basename"),jo(u,"basename"),this.path=st.join(this.dirname||"",u)}get dirname(){return typeof this.path=="string"?st.dirname(this.path):void 0}set dirname(u){fp(this.basename,"dirname"),this.path=st.join(u||"",this.basename)}get extname(){return typeof this.path=="string"?st.extname(this.path):void 0}set extname(u){if(jo(u,"extname"),fp(this.dirname,"extname"),u){if(u.codePointAt(0)!==46)throw new Error("`extname` must start with `.`");if(u.includes(".",1))throw new Error("`extname` cannot contain multiple dots")}this.path=st.join(this.dirname,this.stem+(u||""))}get path(){return this.history[this.history.length-1]}set path(u){uc(u)&&(u=nE(u)),qo(u,"path"),this.path!==u&&this.history.push(u)}get stem(){return typeof this.path=="string"?st.basename(this.path,this.extname):void 0}set stem(u){qo(u,"stem"),jo(u,"stem"),this.path=st.join(this.dirname||"",u+(this.extname||""))}fail(u,a,r){const c=this.message(u,a,r);throw c.fatal=!0,c}info(u,a,r){const c=this.message(u,a,r);return c.fatal=void 0,c}message(u,a,r){const c=new ge(u,a,r);return this.path&&(c.name=this.path+":"+c.name,c.file=this.path),c.fatal=!1,this.messages.push(c),c}toString(u){return this.value===void 0?"":typeof this.value=="string"?this.value:new TextDecoder(u||void 0).decode(this.value)}}function jo(l,u){if(l&&l.includes(st.sep))throw new Error("`"+u+"` cannot be a path: did not expect `"+st.sep+"`")}function qo(l,u){if(!l)throw new Error("`"+u+"` cannot be empty")}function fp(l,u){if(!l)throw new Error("Setting `"+u+"` requires `path` to be set too")}function tE(l){return!!(l&&typeof l=="object"&&"byteLength"in l&&"byteOffset"in l)}const lE=(function(l){const r=this.constructor.prototype,c=r[l],m=function(){return c.apply(m,arguments)};return Object.setPrototypeOf(m,r),m}),iE={}.hasOwnProperty;class Tc extends lE{constructor(){super("copy"),this.Compiler=void 0,this.Parser=void 0,this.attachers=[],this.compiler=void 0,this.freezeIndex=-1,this.frozen=void 0,this.namespace={},this.parser=void 0,this.transformers=Vb()}copy(){const u=new Tc;let a=-1;for(;++a<this.attachers.length;){const r=this.attachers[a];u.use(...r)}return u.data(Xo(!0,{},this.namespace)),u}data(u,a){return typeof u=="string"?arguments.length===2?(Qo("data",this.frozen),this.namespace[u]=a,this):iE.call(this.namespace,u)&&this.namespace[u]||void 0:u?(Qo("data",this.frozen),this.namespace=u,this):this.namespace}freeze(){if(this.frozen)return this;const u=this;for(;++this.freezeIndex<this.attachers.length;){const[a,...r]=this.attachers[this.freezeIndex];if(r[0]===!1)continue;r[0]===!0&&(r[0]=void 0);const c=a.call(u,...r);typeof c=="function"&&this.transformers.use(c)}return this.frozen=!0,this.freezeIndex=Number.POSITIVE_INFINITY,this}parse(u){this.freeze();const a=Pu(u),r=this.parser||this.Parser;return Vo("parse",r),r(String(a),a)}process(u,a){const r=this;return this.freeze(),Vo("process",this.parser||this.Parser),Yo("process",this.compiler||this.Compiler),a?c(void 0,a):new Promise(c);function c(m,f){const h=Pu(u),p=r.parse(h);r.run(p,h,function(_,y,E){if(_||!y||!E)return d(_);const b=y,z=r.stringify(b,E);rE(z)?E.value=z:E.result=z,d(_,E)});function d(_,y){_||!y?f(_):m?m(y):a(void 0,y)}}}processSync(u){let a=!1,r;return this.freeze(),Vo("processSync",this.parser||this.Parser),Yo("processSync",this.compiler||this.Compiler),this.process(u,c),dp("processSync","process",a),r;function c(m,f){a=!0,op(m),r=f}}run(u,a,r){mp(u),this.freeze();const c=this.transformers;return!r&&typeof a=="function"&&(r=a,a=void 0),r?m(void 0,r):new Promise(m);function m(f,h){const p=Pu(a);c.run(u,p,d);function d(_,y,E){const b=y||u;_?h(_):f?f(b):r(void 0,b,E)}}}runSync(u,a){let r=!1,c;return this.run(u,a,m),dp("runSync","run",r),c;function m(f,h){op(f),c=h,r=!0}}stringify(u,a){this.freeze();const r=Pu(a),c=this.compiler||this.Compiler;return Yo("stringify",c),mp(u),c(u,r)}use(u,...a){const r=this.attachers,c=this.namespace;if(Qo("use",this.frozen),u!=null)if(typeof u=="function")p(u,a);else if(typeof u=="object")Array.isArray(u)?h(u):f(u);else throw new TypeError("Expected usable value, not `"+u+"`");return this;function m(d){if(typeof d=="function")p(d,[]);else if(typeof d=="object")if(Array.isArray(d)){const[_,...y]=d;p(_,y)}else f(d);else throw new TypeError("Expected usable value, not `"+d+"`")}function f(d){if(!("plugins"in d)&&!("settings"in d))throw new Error("Expected usable value but received an empty preset, which is probably a mistake: presets typically come with `plugins` and sometimes with `settings`, but this has neither");h(d.plugins),d.settings&&(c.settings=Xo(!0,c.settings,d.settings))}function h(d){let _=-1;if(d!=null)if(Array.isArray(d))for(;++_<d.length;){const y=d[_];m(y)}else throw new TypeError("Expected a list of plugins, not `"+d+"`")}function p(d,_){let y=-1,E=-1;for(;++y<r.length;)if(r[y][0]===d){E=y;break}if(E===-1)r.push([d,..._]);else if(_.length>0){let[b,...z]=_;const I=r[E][1];ac(I)&&ac(b)&&(b=Xo(!0,I,b)),r[E]=[d,b,...z]}}}}const aE=new Tc().freeze();function Vo(l,u){if(typeof u!="function")throw new TypeError("Cannot `"+l+"` without `parser`")}function Yo(l,u){if(typeof u!="function")throw new TypeError("Cannot `"+l+"` without `compiler`")}function Qo(l,u){if(u)throw new Error("Cannot call `"+l+"` on a frozen processor.\nCreate a new processor first, by calling it: use `processor()` instead of `processor`.")}function mp(l){if(!ac(l)||typeof l.type!="string")throw new TypeError("Expected node, got `"+l+"`")}function dp(l,u,a){if(!a)throw new Error("`"+l+"` finished async. Use `"+u+"` instead")}function Pu(l){return uE(l)?l:new ug(l)}function uE(l){return!!(l&&typeof l=="object"&&"message"in l&&"messages"in l)}function rE(l){return typeof l=="string"||sE(l)}function sE(l){return!!(l&&typeof l=="object"&&"byteLength"in l&&"byteOffset"in l)}const oE="https://github.com/remarkjs/react-markdown/blob/main/changelog.md",hp=[],pp={allowDangerousHtml:!0},cE=/^(https?|ircs?|mailto|xmpp)$/i,fE=[{from:"astPlugins",id:"remove-buggy-html-in-markdown-parser"},{from:"allowDangerousHtml",id:"remove-buggy-html-in-markdown-parser"},{from:"allowNode",id:"replace-allownode-allowedtypes-and-disallowedtypes",to:"allowElement"},{from:"allowedTypes",id:"replace-allownode-allowedtypes-and-disallowedtypes",to:"allowedElements"},{from:"className",id:"remove-classname"},{from:"disallowedTypes",id:"replace-allownode-allowedtypes-and-disallowedtypes",to:"disallowedElements"},{from:"escapeHtml",id:"remove-buggy-html-in-markdown-parser"},{from:"includeElementIndex",id:"#remove-includeelementindex"},{from:"includeNodeIndex",id:"change-includenodeindex-to-includeelementindex"},{from:"linkTarget",id:"remove-linktarget"},{from:"plugins",id:"change-plugins-to-remarkplugins",to:"remarkPlugins"},{from:"rawSourcePos",id:"#remove-rawsourcepos"},{from:"renderers",id:"change-renderers-to-components",to:"components"},{from:"source",id:"change-source-to-children",to:"children"},{from:"sourcePos",id:"#remove-sourcepos"},{from:"transformImageUri",id:"#add-urltransform",to:"urlTransform"},{from:"transformLinkUri",id:"#add-urltransform",to:"urlTransform"}];function mE(l){const u=dE(l),a=hE(l);return pE(u.runSync(u.parse(a),a),l)}function dE(l){const u=l.rehypePlugins||hp,a=l.remarkPlugins||hp,r=l.remarkRehypeOptions?{...l.remarkRehypeOptions,...pp}:pp;return aE().use(F0).use(a).use(Hb,r).use(u)}function hE(l){const u=l.children||"",a=new ug;return typeof u=="string"&&(a.value=u),a}function pE(l,u){const a=u.allowedElements,r=u.allowElement,c=u.components,m=u.disallowedElements,f=u.skipHtml,h=u.unwrapDisallowed,p=u.urlTransform||gE;for(const _ of fE)Object.hasOwn(u,_.from)&&(""+_.from+(_.to?"use `"+_.to+"` instead":"remove it")+oE+_.id,void 0);return xc(l,d),C1(l,{Fragment:J.Fragment,components:c,ignoreInvalidStyle:!0,jsx:J.jsx,jsxs:J.jsxs,passKeys:!0,passNode:!0});function d(_,y,E){if(_.type==="raw"&&E&&typeof y=="number")return f?E.children.splice(y,1):E.children[y]={type:"text",value:_.value},y;if(_.type==="element"){let b;for(b in Uo)if(Object.hasOwn(Uo,b)&&Object.hasOwn(_.properties,b)){const z=_.properties[b],I=Uo[b];(I===null||I.includes(_.tagName))&&(_.properties[b]=p(String(z||""),b,_))}}if(_.type==="element"){let b=a?!a.includes(_.tagName):m?m.includes(_.tagName):!1;if(!b&&r&&typeof y=="number"&&(b=!r(_,y,E)),b&&E&&typeof y=="number")return h&&_.children?E.children.splice(y,1,..._.children):E.children.splice(y,1),y}}}function gE(l){const u=l.indexOf(":"),a=l.indexOf("?"),r=l.indexOf("#"),c=l.indexOf("/");return u===-1||c!==-1&&u>c||a!==-1&&u>a||r!==-1&&u>r||cE.test(l.slice(0,u))?l:""}function gp(l,u){const a=String(l);if(typeof u!="string")throw new TypeError("Expected character");let r=0,c=a.indexOf(u);for(;c!==-1;)r++,c=a.indexOf(u,c+u.length);return r}function yE(l){if(typeof l!="string")throw new TypeError("Expected a string");return l.replace(/[|\\{}()[\]^$+*?.]/g,"\\$&").replace(/-/g,"\\x2d")}function _E(l,u,a){const c=cr((a||{}).ignore||[]),m=vE(u);let f=-1;for(;++f<m.length;)ag(l,"text",h);function h(d,_){let y=-1,E;for(;++y<_.length;){const b=_[y],z=E?E.children:void 0;if(c(b,z?z.indexOf(b):void 0,E))return;E=b}if(E)return p(d,_)}function p(d,_){const y=_[_.length-1],E=m[f][0],b=m[f][1];let z=0;const Y=y.children.indexOf(d);let O=!1,F=[];E.lastIndex=0;let q=E.exec(d.value);for(;q;){const on=q.index,mn={index:q.index,input:q.input,stack:[..._,d]};let B=b(...q,mn);if(typeof B=="string"&&(B=B.length>0?{type:"text",value:B}:void 0),B===!1?E.lastIndex=on+1:(z!==on&&F.push({type:"text",value:d.value.slice(z,on)}),Array.isArray(B)?F.push(...B):B&&F.push(B),z=on+q[0].length,O=!0),!E.global)break;q=E.exec(d.value)}return O?(z<d.value.length&&F.push({type:"text",value:d.value.slice(z)}),y.children.splice(Y,1,...F)):F=[d],Y+F.length}}function vE(l){const u=[];if(!Array.isArray(l))throw new TypeError("Expected find and replace tuple or list of tuples");const a=!l[0]||Array.isArray(l[0])?l:[l];let r=-1;for(;++r<a.length;){const c=a[r];u.push([bE(c[0]),EE(c[1])])}return u}function bE(l){return typeof l=="string"?new RegExp(yE(l),"g"):l}function EE(l){return typeof l=="function"?l:function(){return l}}const Fo="phrasing",Zo=["autolink","link","image","label"];function xE(){return{transforms:[wE],enter:{literalAutolink:SE,literalAutolinkEmail:Ko,literalAutolinkHttp:Ko,literalAutolinkWww:Ko},exit:{literalAutolink:RE,literalAutolinkEmail:zE,literalAutolinkHttp:kE,literalAutolinkWww:AE}}}function TE(){return{unsafe:[{character:"@",before:"[+\\-.\\w]",after:"[\\-.\\w]",inConstruct:Fo,notInConstruct:Zo},{character:".",before:"[Ww]",after:"[\\-.\\w]",inConstruct:Fo,notInConstruct:Zo},{character:":",before:"[ps]",after:"\\/",inConstruct:Fo,notInConstruct:Zo}]}}function SE(l){this.enter({type:"link",title:null,url:"",children:[]},l)}function Ko(l){this.config.enter.autolinkProtocol.call(this,l)}function kE(l){this.config.exit.autolinkProtocol.call(this,l)}function AE(l){this.config.exit.data.call(this,l);const u=this.stack[this.stack.length-1];u.type,u.url="http://"+this.sliceSerialize(l)}function zE(l){this.config.exit.autolinkEmail.call(this,l)}function RE(l){this.exit(l)}function wE(l){_E(l,[[/(https?:\/\/|www(?=\.))([-.\w]+)([^ \t\r\n]*)/gi,CE],[new RegExp("(?<=^|\\s|\\p{P}|\\p{S})([-.\\w+]+)@([-\\w]+(?:\\.[-\\w]+)+)","gu"),NE]],{ignore:["link","linkReference"]})}function CE(l,u,a,r,c){let m="";if(!rg(c)||(/^w/i.test(u)&&(a=u+a,u="",m="http://"),!DE(a)))return!1;const f=OE(a+r);if(!f[0])return!1;const h={type:"link",title:null,url:m+u+f[0],children:[{type:"text",value:u+f[0]}]};return f[1]?[h,{type:"text",value:f[1]}]:h}function NE(l,u,a,r){return!rg(r,!0)||/[-\d_]$/.test(a)?!1:{type:"link",title:null,url:"mailto:"+u+"@"+a,children:[{type:"text",value:u+"@"+a}]}}function DE(l){const u=l.split(".");return!(u.length<2||u[u.length-1]&&(/_/.test(u[u.length-1])||!/[a-zA-Z\d]/.test(u[u.length-1]))||u[u.length-2]&&(/_/.test(u[u.length-2])||!/[a-zA-Z\d]/.test(u[u.length-2])))}function OE(l){const u=/[!"&'),.:;<>?\]}]+$/.exec(l);if(!u)return[l,void 0];l=l.slice(0,u.index);let a=u[0],r=a.indexOf(")");const c=gp(l,"(");let m=gp(l,")");for(;r!==-1&&c>m;)l+=a.slice(0,r+1),a=a.slice(r+1),r=a.indexOf(")"),m++;return[l,a]}function rg(l,u){const a=l.input.charCodeAt(l.index-1);return(l.index===0||Sl(a)||rr(a))&&(!u||a!==47)}sg.peek=jE;function ME(){this.buffer()}function LE(l){this.enter({type:"footnoteReference",identifier:"",label:""},l)}function UE(){this.buffer()}function BE(l){this.enter({type:"footnoteDefinition",identifier:"",label:"",children:[]},l)}function GE(l){const u=this.resume(),a=this.stack[this.stack.length-1];a.type,a.identifier=lt(this.sliceSerialize(l)).toLowerCase(),a.label=u}function IE(l){this.exit(l)}function XE(l){const u=this.resume(),a=this.stack[this.stack.length-1];a.type,a.identifier=lt(this.sliceSerialize(l)).toLowerCase(),a.label=u}function HE(l){this.exit(l)}function jE(){return"["}function sg(l,u,a,r){const c=a.createTracker(r);let m=c.move("[^");const f=a.enter("footnoteReference"),h=a.enter("reference");return m+=c.move(a.safe(a.associationId(l),{after:"]",before:m})),h(),f(),m+=c.move("]"),m}function qE(){return{enter:{gfmFootnoteCallString:ME,gfmFootnoteCall:LE,gfmFootnoteDefinitionLabelString:UE,gfmFootnoteDefinition:BE},exit:{gfmFootnoteCallString:GE,gfmFootnoteCall:IE,gfmFootnoteDefinitionLabelString:XE,gfmFootnoteDefinition:HE}}}function VE(l){let u=!1;return l&&l.firstLineBlank&&(u=!0),{handlers:{footnoteDefinition:a,footnoteReference:sg},unsafe:[{character:"[",inConstruct:["label","phrasing","reference"]}]};function a(r,c,m,f){const h=m.createTracker(f);let p=h.move("[^");const d=m.enter("footnoteDefinition"),_=m.enter("label");return p+=h.move(m.safe(m.associationId(r),{before:p,after:"]"})),_(),p+=h.move("]:"),r.children&&r.children.length>0&&(h.shift(4),p+=h.move((u?`
`:" ")+m.indentLines(m.containerFlow(r,h.current()),u?og:YE))),d(),p}}function YE(l,u,a){return u===0?l:og(l,u,a)}function og(l,u,a){return(a?"":"    ")+l}const QE=["autolink","destinationLiteral","destinationRaw","reference","titleQuote","titleApostrophe"];cg.peek=WE;function FE(){return{canContainEols:["delete"],enter:{strikethrough:KE},exit:{strikethrough:JE}}}function ZE(){return{unsafe:[{character:"~",inConstruct:"phrasing",notInConstruct:QE}],handlers:{delete:cg}}}function KE(l){this.enter({type:"delete",children:[]},l)}function JE(l){this.exit(l)}function cg(l,u,a,r){const c=a.createTracker(r),m=a.enter("strikethrough");let f=c.move("~~");return f+=a.containerPhrasing(l,{...c.current(),before:f,after:"~"}),f+=c.move("~~"),m(),f}function WE(){return"~"}function $E(l){return l.length}function PE(l,u){const a=u||{},r=(a.align||[]).concat(),c=a.stringLength||$E,m=[],f=[],h=[],p=[];let d=0,_=-1;for(;++_<l.length;){const I=[],Y=[];let O=-1;for(l[_].length>d&&(d=l[_].length);++O<l[_].length;){const F=nx(l[_][O]);if(a.alignDelimiters!==!1){const q=c(F);Y[O]=q,(p[O]===void 0||q>p[O])&&(p[O]=q)}I.push(F)}f[_]=I,h[_]=Y}let y=-1;if(typeof r=="object"&&"length"in r)for(;++y<d;)m[y]=yp(r[y]);else{const I=yp(r);for(;++y<d;)m[y]=I}y=-1;const E=[],b=[];for(;++y<d;){const I=m[y];let Y="",O="";I===99?(Y=":",O=":"):I===108?Y=":":I===114&&(O=":");let F=a.alignDelimiters===!1?1:Math.max(1,p[y]-Y.length-O.length);const q=Y+"-".repeat(F)+O;a.alignDelimiters!==!1&&(F=Y.length+F+O.length,F>p[y]&&(p[y]=F),b[y]=F),E[y]=q}f.splice(1,0,E),h.splice(1,0,b),_=-1;const z=[];for(;++_<f.length;){const I=f[_],Y=h[_];y=-1;const O=[];for(;++y<d;){const F=I[y]||"";let q="",on="";if(a.alignDelimiters!==!1){const mn=p[y]-(Y[y]||0),B=m[y];B===114?q=" ".repeat(mn):B===99?mn%2?(q=" ".repeat(mn/2+.5),on=" ".repeat(mn/2-.5)):(q=" ".repeat(mn/2),on=q):on=" ".repeat(mn)}a.delimiterStart!==!1&&!y&&O.push("|"),a.padding!==!1&&!(a.alignDelimiters===!1&&F==="")&&(a.delimiterStart!==!1||y)&&O.push(" "),a.alignDelimiters!==!1&&O.push(q),O.push(F),a.alignDelimiters!==!1&&O.push(on),a.padding!==!1&&O.push(" "),(a.delimiterEnd!==!1||y!==d-1)&&O.push("|")}z.push(a.delimiterEnd===!1?O.join("").replace(/ +$/,""):O.join(""))}return z.join(`
`)}function nx(l){return l==null?"":String(l)}function yp(l){const u=typeof l=="string"?l.codePointAt(0):0;return u===67||u===99?99:u===76||u===108?108:u===82||u===114?114:0}function ex(l,u,a,r){const c=a.enter("blockquote"),m=a.createTracker(r);m.move("> "),m.shift(2);const f=a.indentLines(a.containerFlow(l,m.current()),tx);return c(),f}function tx(l,u,a){return">"+(a?"":" ")+l}function lx(l,u){return _p(l,u.inConstruct,!0)&&!_p(l,u.notInConstruct,!1)}function _p(l,u,a){if(typeof u=="string"&&(u=[u]),!u||u.length===0)return a;let r=-1;for(;++r<u.length;)if(l.includes(u[r]))return!0;return!1}function vp(l,u,a,r){let c=-1;for(;++c<a.unsafe.length;)if(a.unsafe[c].character===`
`&&lx(a.stack,a.unsafe[c]))return/[ \t]/.test(r.before)?"":" ";return`\\
`}function ix(l,u){const a=String(l);let r=a.indexOf(u),c=r,m=0,f=0;if(typeof u!="string")throw new TypeError("Expected substring");for(;r!==-1;)r===c?++m>f&&(f=m):m=1,c=r+u.length,r=a.indexOf(u,c);return f}function ax(l,u){return!!(u.options.fences===!1&&l.value&&!l.lang&&/[^ \r\n]/.test(l.value)&&!/^[\t ]*(?:[\r\n]|$)|(?:^|[\r\n])[\t ]*$/.test(l.value))}function ux(l){const u=l.options.fence||"`";if(u!=="`"&&u!=="~")throw new Error("Cannot serialize code with `"+u+"` for `options.fence`, expected `` ` `` or `~`");return u}function rx(l,u,a,r){const c=ux(a),m=l.value||"",f=c==="`"?"GraveAccent":"Tilde";if(ax(l,a)){const y=a.enter("codeIndented"),E=a.indentLines(m,sx);return y(),E}const h=a.createTracker(r),p=c.repeat(Math.max(ix(m,c)+1,3)),d=a.enter("codeFenced");let _=h.move(p);if(l.lang){const y=a.enter(`codeFencedLang${f}`);_+=h.move(a.safe(l.lang,{before:_,after:" ",encode:["`"],...h.current()})),y()}if(l.lang&&l.meta){const y=a.enter(`codeFencedMeta${f}`);_+=h.move(" "),_+=h.move(a.safe(l.meta,{before:_,after:`
`,encode:["`"],...h.current()})),y()}return _+=h.move(`
`),m&&(_+=h.move(m+`
`)),_+=h.move(p),d(),_}function sx(l,u,a){return(a?"":"    ")+l}function Sc(l){const u=l.options.quote||'"';if(u!=='"'&&u!=="'")throw new Error("Cannot serialize title with `"+u+"` for `options.quote`, expected `\"`, or `'`");return u}function ox(l,u,a,r){const c=Sc(a),m=c==='"'?"Quote":"Apostrophe",f=a.enter("definition");let h=a.enter("label");const p=a.createTracker(r);let d=p.move("[");return d+=p.move(a.safe(a.associationId(l),{before:d,after:"]",...p.current()})),d+=p.move("]: "),h(),!l.url||/[\0- \u007F]/.test(l.url)?(h=a.enter("destinationLiteral"),d+=p.move("<"),d+=p.move(a.safe(l.url,{before:d,after:">",...p.current()})),d+=p.move(">")):(h=a.enter("destinationRaw"),d+=p.move(a.safe(l.url,{before:d,after:l.title?" ":`
`,...p.current()}))),h(),l.title&&(h=a.enter(`title${m}`),d+=p.move(" "+c),d+=p.move(a.safe(l.title,{before:d,after:c,...p.current()})),d+=p.move(c),h()),f(),d}function cx(l){const u=l.options.emphasis||"*";if(u!=="*"&&u!=="_")throw new Error("Cannot serialize emphasis with `"+u+"` for `options.emphasis`, expected `*`, or `_`");return u}function Ra(l){return"&#x"+l.toString(16).toUpperCase()+";"}function ar(l,u,a){const r=bi(l),c=bi(u);return r===void 0?c===void 0?a==="_"?{inside:!0,outside:!0}:{inside:!1,outside:!1}:c===1?{inside:!0,outside:!0}:{inside:!1,outside:!0}:r===1?c===void 0?{inside:!1,outside:!1}:c===1?{inside:!0,outside:!0}:{inside:!1,outside:!1}:c===void 0?{inside:!1,outside:!1}:c===1?{inside:!0,outside:!1}:{inside:!1,outside:!1}}fg.peek=fx;function fg(l,u,a,r){const c=cx(a),m=a.enter("emphasis"),f=a.createTracker(r),h=f.move(c);let p=f.move(a.containerPhrasing(l,{after:c,before:h,...f.current()}));const d=p.charCodeAt(0),_=ar(r.before.charCodeAt(r.before.length-1),d,c);_.inside&&(p=Ra(d)+p.slice(1));const y=p.charCodeAt(p.length-1),E=ar(r.after.charCodeAt(0),y,c);E.inside&&(p=p.slice(0,-1)+Ra(y));const b=f.move(c);return m(),a.attentionEncodeSurroundingInfo={after:E.outside,before:_.outside},h+p+b}function fx(l,u,a){return a.options.emphasis||"*"}function mx(l,u){let a=!1;return xc(l,function(r){if("value"in r&&/\r?\n|\r/.test(r.value)||r.type==="break")return a=!0,lc}),!!((!l.depth||l.depth<3)&&pc(l)&&(u.options.setext||a))}function dx(l,u,a,r){const c=Math.max(Math.min(6,l.depth||1),1),m=a.createTracker(r);if(mx(l,a)){const _=a.enter("headingSetext"),y=a.enter("phrasing"),E=a.containerPhrasing(l,{...m.current(),before:`
`,after:`
`});return y(),_(),E+`
`+(c===1?"=":"-").repeat(E.length-(Math.max(E.lastIndexOf("\r"),E.lastIndexOf(`
`))+1))}const f="#".repeat(c),h=a.enter("headingAtx"),p=a.enter("phrasing");m.move(f+" ");let d=a.containerPhrasing(l,{before:"# ",after:`
`,...m.current()});return/^[\t ]/.test(d)&&(d=Ra(d.charCodeAt(0))+d.slice(1)),d=d?f+" "+d:f,a.options.closeAtx&&(d+=" "+f),p(),h(),d}mg.peek=hx;function mg(l){return l.value||""}function hx(){return"<"}dg.peek=px;function dg(l,u,a,r){const c=Sc(a),m=c==='"'?"Quote":"Apostrophe",f=a.enter("image");let h=a.enter("label");const p=a.createTracker(r);let d=p.move("![");return d+=p.move(a.safe(l.alt,{before:d,after:"]",...p.current()})),d+=p.move("]("),h(),!l.url&&l.title||/[\0- \u007F]/.test(l.url)?(h=a.enter("destinationLiteral"),d+=p.move("<"),d+=p.move(a.safe(l.url,{before:d,after:">",...p.current()})),d+=p.move(">")):(h=a.enter("destinationRaw"),d+=p.move(a.safe(l.url,{before:d,after:l.title?" ":")",...p.current()}))),h(),l.title&&(h=a.enter(`title${m}`),d+=p.move(" "+c),d+=p.move(a.safe(l.title,{before:d,after:c,...p.current()})),d+=p.move(c),h()),d+=p.move(")"),f(),d}function px(){return"!"}hg.peek=gx;function hg(l,u,a,r){const c=l.referenceType,m=a.enter("imageReference");let f=a.enter("label");const h=a.createTracker(r);let p=h.move("![");const d=a.safe(l.alt,{before:p,after:"]",...h.current()});p+=h.move(d+"]["),f();const _=a.stack;a.stack=[],f=a.enter("reference");const y=a.safe(a.associationId(l),{before:p,after:"]",...h.current()});return f(),a.stack=_,m(),c==="full"||!d||d!==y?p+=h.move(y+"]"):c==="shortcut"?p=p.slice(0,-1):p+=h.move("]"),p}function gx(){return"!"}pg.peek=yx;function pg(l,u,a){let r=l.value||"",c="`",m=-1;for(;new RegExp("(^|[^`])"+c+"([^`]|$)").test(r);)c+="`";for(/[^ \r\n]/.test(r)&&(/^[ \r\n]/.test(r)&&/[ \r\n]$/.test(r)||/^`|`$/.test(r))&&(r=" "+r+" ");++m<a.unsafe.length;){const f=a.unsafe[m],h=a.compilePattern(f);let p;if(f.atBreak)for(;p=h.exec(r);){let d=p.index;r.charCodeAt(d)===10&&r.charCodeAt(d-1)===13&&d--,r=r.slice(0,d)+" "+r.slice(p.index+1)}}return c+r+c}function yx(){return"`"}function gg(l,u){const a=pc(l);return!!(!u.options.resourceLink&&l.url&&!l.title&&l.children&&l.children.length===1&&l.children[0].type==="text"&&(a===l.url||"mailto:"+a===l.url)&&/^[a-z][a-z+.-]+:/i.test(l.url)&&!/[\0- <>\u007F]/.test(l.url))}yg.peek=_x;function yg(l,u,a,r){const c=Sc(a),m=c==='"'?"Quote":"Apostrophe",f=a.createTracker(r);let h,p;if(gg(l,a)){const _=a.stack;a.stack=[],h=a.enter("autolink");let y=f.move("<");return y+=f.move(a.containerPhrasing(l,{before:y,after:">",...f.current()})),y+=f.move(">"),h(),a.stack=_,y}h=a.enter("link"),p=a.enter("label");let d=f.move("[");return d+=f.move(a.containerPhrasing(l,{before:d,after:"](",...f.current()})),d+=f.move("]("),p(),!l.url&&l.title||/[\0- \u007F]/.test(l.url)?(p=a.enter("destinationLiteral"),d+=f.move("<"),d+=f.move(a.safe(l.url,{before:d,after:">",...f.current()})),d+=f.move(">")):(p=a.enter("destinationRaw"),d+=f.move(a.safe(l.url,{before:d,after:l.title?" ":")",...f.current()}))),p(),l.title&&(p=a.enter(`title${m}`),d+=f.move(" "+c),d+=f.move(a.safe(l.title,{before:d,after:c,...f.current()})),d+=f.move(c),p()),d+=f.move(")"),h(),d}function _x(l,u,a){return gg(l,a)?"<":"["}_g.peek=vx;function _g(l,u,a,r){const c=l.referenceType,m=a.enter("linkReference");let f=a.enter("label");const h=a.createTracker(r);let p=h.move("[");const d=a.containerPhrasing(l,{before:p,after:"]",...h.current()});p+=h.move(d+"]["),f();const _=a.stack;a.stack=[],f=a.enter("reference");const y=a.safe(a.associationId(l),{before:p,after:"]",...h.current()});return f(),a.stack=_,m(),c==="full"||!d||d!==y?p+=h.move(y+"]"):c==="shortcut"?p=p.slice(0,-1):p+=h.move("]"),p}function vx(){return"["}function kc(l){const u=l.options.bullet||"*";if(u!=="*"&&u!=="+"&&u!=="-")throw new Error("Cannot serialize items with `"+u+"` for `options.bullet`, expected `*`, `+`, or `-`");return u}function bx(l){const u=kc(l),a=l.options.bulletOther;if(!a)return u==="*"?"-":"*";if(a!=="*"&&a!=="+"&&a!=="-")throw new Error("Cannot serialize items with `"+a+"` for `options.bulletOther`, expected `*`, `+`, or `-`");if(a===u)throw new Error("Expected `bullet` (`"+u+"`) and `bulletOther` (`"+a+"`) to be different");return a}function Ex(l){const u=l.options.bulletOrdered||".";if(u!=="."&&u!==")")throw new Error("Cannot serialize items with `"+u+"` for `options.bulletOrdered`, expected `.` or `)`");return u}function vg(l){const u=l.options.rule||"*";if(u!=="*"&&u!=="-"&&u!=="_")throw new Error("Cannot serialize rules with `"+u+"` for `options.rule`, expected `*`, `-`, or `_`");return u}function xx(l,u,a,r){const c=a.enter("list"),m=a.bulletCurrent;let f=l.ordered?Ex(a):kc(a);const h=l.ordered?f==="."?")":".":bx(a);let p=u&&a.bulletLastUsed?f===a.bulletLastUsed:!1;if(!l.ordered){const _=l.children?l.children[0]:void 0;if((f==="*"||f==="-")&&_&&(!_.children||!_.children[0])&&a.stack[a.stack.length-1]==="list"&&a.stack[a.stack.length-2]==="listItem"&&a.stack[a.stack.length-3]==="list"&&a.stack[a.stack.length-4]==="listItem"&&a.indexStack[a.indexStack.length-1]===0&&a.indexStack[a.indexStack.length-2]===0&&a.indexStack[a.indexStack.length-3]===0&&(p=!0),vg(a)===f&&_){let y=-1;for(;++y<l.children.length;){const E=l.children[y];if(E&&E.type==="listItem"&&E.children&&E.children[0]&&E.children[0].type==="thematicBreak"){p=!0;break}}}}p&&(f=h),a.bulletCurrent=f;const d=a.containerFlow(l,r);return a.bulletLastUsed=f,a.bulletCurrent=m,c(),d}function Tx(l){const u=l.options.listItemIndent||"one";if(u!=="tab"&&u!=="one"&&u!=="mixed")throw new Error("Cannot serialize items with `"+u+"` for `options.listItemIndent`, expected `tab`, `one`, or `mixed`");return u}function Sx(l,u,a,r){const c=Tx(a);let m=a.bulletCurrent||kc(a);u&&u.type==="list"&&u.ordered&&(m=(typeof u.start=="number"&&u.start>-1?u.start:1)+(a.options.incrementListMarker===!1?0:u.children.indexOf(l))+m);let f=m.length+1;(c==="tab"||c==="mixed"&&(u&&u.type==="list"&&u.spread||l.spread))&&(f=Math.ceil(f/4)*4);const h=a.createTracker(r);h.move(m+" ".repeat(f-m.length)),h.shift(f);const p=a.enter("listItem"),d=a.indentLines(a.containerFlow(l,h.current()),_);return p(),d;function _(y,E,b){return E?(b?"":" ".repeat(f))+y:(b?m:m+" ".repeat(f-m.length))+y}}function kx(l,u,a,r){const c=a.enter("paragraph"),m=a.enter("phrasing"),f=a.containerPhrasing(l,r);return m(),c(),f}const Ax=cr(["break","delete","emphasis","footnote","footnoteReference","image","imageReference","inlineCode","inlineMath","link","linkReference","mdxJsxTextElement","mdxTextExpression","strong","text","textDirective"]);function zx(l,u,a,r){return(l.children.some(function(f){return Ax(f)})?a.containerPhrasing:a.containerFlow).call(a,l,r)}function Rx(l){const u=l.options.strong||"*";if(u!=="*"&&u!=="_")throw new Error("Cannot serialize strong with `"+u+"` for `options.strong`, expected `*`, or `_`");return u}bg.peek=wx;function bg(l,u,a,r){const c=Rx(a),m=a.enter("strong"),f=a.createTracker(r),h=f.move(c+c);let p=f.move(a.containerPhrasing(l,{after:c,before:h,...f.current()}));const d=p.charCodeAt(0),_=ar(r.before.charCodeAt(r.before.length-1),d,c);_.inside&&(p=Ra(d)+p.slice(1));const y=p.charCodeAt(p.length-1),E=ar(r.after.charCodeAt(0),y,c);E.inside&&(p=p.slice(0,-1)+Ra(y));const b=f.move(c+c);return m(),a.attentionEncodeSurroundingInfo={after:E.outside,before:_.outside},h+p+b}function wx(l,u,a){return a.options.strong||"*"}function Cx(l,u,a,r){return a.safe(l.value,r)}function Nx(l){const u=l.options.ruleRepetition||3;if(u<3)throw new Error("Cannot serialize rules with repetition `"+u+"` for `options.ruleRepetition`, expected `3` or more");return u}function Dx(l,u,a){const r=(vg(a)+(a.options.ruleSpaces?" ":"")).repeat(Nx(a));return a.options.ruleSpaces?r.slice(0,-1):r}const Eg={blockquote:ex,break:vp,code:rx,definition:ox,emphasis:fg,hardBreak:vp,heading:dx,html:mg,image:dg,imageReference:hg,inlineCode:pg,link:yg,linkReference:_g,list:xx,listItem:Sx,paragraph:kx,root:zx,strong:bg,text:Cx,thematicBreak:Dx};function Ox(){return{enter:{table:Mx,tableData:bp,tableHeader:bp,tableRow:Ux},exit:{codeText:Bx,table:Lx,tableData:Jo,tableHeader:Jo,tableRow:Jo}}}function Mx(l){const u=l._align;this.enter({type:"table",align:u.map(function(a){return a==="none"?null:a}),children:[]},l),this.data.inTable=!0}function Lx(l){this.exit(l),this.data.inTable=void 0}function Ux(l){this.enter({type:"tableRow",children:[]},l)}function Jo(l){this.exit(l)}function bp(l){this.enter({type:"tableCell",children:[]},l)}function Bx(l){let u=this.resume();this.data.inTable&&(u=u.replace(/\\([\\|])/g,Gx));const a=this.stack[this.stack.length-1];a.type,a.value=u,this.exit(l)}function Gx(l,u){return u==="|"?u:l}function Ix(l){const u=l||{},a=u.tableCellPadding,r=u.tablePipeAlign,c=u.stringLength,m=a?" ":"|";return{unsafe:[{character:"\r",inConstruct:"tableCell"},{character:`
`,inConstruct:"tableCell"},{atBreak:!0,character:"|",after:"[	 :-]"},{character:"|",inConstruct:"tableCell"},{atBreak:!0,character:":",after:"-"},{atBreak:!0,character:"-",after:"[:|-]"}],handlers:{inlineCode:E,table:f,tableCell:p,tableRow:h}};function f(b,z,I,Y){return d(_(b,I,Y),b.align)}function h(b,z,I,Y){const O=y(b,I,Y),F=d([O]);return F.slice(0,F.indexOf(`
`))}function p(b,z,I,Y){const O=I.enter("tableCell"),F=I.enter("phrasing"),q=I.containerPhrasing(b,{...Y,before:m,after:m});return F(),O(),q}function d(b,z){return PE(b,{align:z,alignDelimiters:r,padding:a,stringLength:c})}function _(b,z,I){const Y=b.children;let O=-1;const F=[],q=z.enter("table");for(;++O<Y.length;)F[O]=y(Y[O],z,I);return q(),F}function y(b,z,I){const Y=b.children;let O=-1;const F=[],q=z.enter("tableRow");for(;++O<Y.length;)F[O]=p(Y[O],b,z,I);return q(),F}function E(b,z,I){let Y=Eg.inlineCode(b,z,I);return I.stack.includes("tableCell")&&(Y=Y.replace(/\|/g,"\\$&")),Y}}function Xx(){return{exit:{taskListCheckValueChecked:Ep,taskListCheckValueUnchecked:Ep,paragraph:jx}}}function Hx(){return{unsafe:[{atBreak:!0,character:"-",after:"[:|-]"}],handlers:{listItem:qx}}}function Ep(l){const u=this.stack[this.stack.length-2];u.type,u.checked=l.type==="taskListCheckValueChecked"}function jx(l){const u=this.stack[this.stack.length-2];if(u&&u.type==="listItem"&&typeof u.checked=="boolean"){const a=this.stack[this.stack.length-1];a.type;const r=a.children[0];if(r&&r.type==="text"){const c=u.children;let m=-1,f;for(;++m<c.length;){const h=c[m];if(h.type==="paragraph"){f=h;break}}f===a&&(r.value=r.value.slice(1),r.value.length===0?a.children.shift():a.position&&r.position&&typeof r.position.start.offset=="number"&&(r.position.start.column++,r.position.start.offset++,a.position.start=Object.assign({},r.position.start)))}}this.exit(l)}function qx(l,u,a,r){const c=l.children[0],m=typeof l.checked=="boolean"&&c&&c.type==="paragraph",f="["+(l.checked?"x":" ")+"] ",h=a.createTracker(r);m&&h.move(f);let p=Eg.listItem(l,u,a,{...r,...h.current()});return m&&(p=p.replace(/^(?:[*+-]|\d+\.)([\r\n]| {1,3})/,d)),p;function d(_){return _+f}}function Vx(){return[xE(),qE(),FE(),Ox(),Xx()]}function Yx(l){return{extensions:[TE(),VE(l),ZE(),Ix(l),Hx()]}}const Qx={tokenize:$x,partial:!0},xg={tokenize:Px,partial:!0},Tg={tokenize:nT,partial:!0},Sg={tokenize:eT,partial:!0},Fx={tokenize:tT,partial:!0},kg={name:"wwwAutolink",tokenize:Jx,previous:zg},Ag={name:"protocolAutolink",tokenize:Wx,previous:Rg},Nt={name:"emailAutolink",tokenize:Kx,previous:wg},ot={};function Zx(){return{text:ot}}let Tl=48;for(;Tl<123;)ot[Tl]=Nt,Tl++,Tl===58?Tl=65:Tl===91&&(Tl=97);ot[43]=Nt;ot[45]=Nt;ot[46]=Nt;ot[95]=Nt;ot[72]=[Nt,Ag];ot[104]=[Nt,Ag];ot[87]=[Nt,kg];ot[119]=[Nt,kg];function Kx(l,u,a){const r=this;let c,m;return f;function f(y){return!rc(y)||!wg.call(r,r.previous)||Ac(r.events)?a(y):(l.enter("literalAutolink"),l.enter("literalAutolinkEmail"),h(y))}function h(y){return rc(y)?(l.consume(y),h):y===64?(l.consume(y),p):a(y)}function p(y){return y===46?l.check(Fx,_,d)(y):y===45||y===95||pe(y)?(m=!0,l.consume(y),p):_(y)}function d(y){return l.consume(y),c=!0,p}function _(y){return m&&c&&be(r.previous)?(l.exit("literalAutolinkEmail"),l.exit("literalAutolink"),u(y)):a(y)}}function Jx(l,u,a){const r=this;return c;function c(f){return f!==87&&f!==119||!zg.call(r,r.previous)||Ac(r.events)?a(f):(l.enter("literalAutolink"),l.enter("literalAutolinkWww"),l.check(Qx,l.attempt(xg,l.attempt(Tg,m),a),a)(f))}function m(f){return l.exit("literalAutolinkWww"),l.exit("literalAutolink"),u(f)}}function Wx(l,u,a){const r=this;let c="",m=!1;return f;function f(y){return(y===72||y===104)&&Rg.call(r,r.previous)&&!Ac(r.events)?(l.enter("literalAutolink"),l.enter("literalAutolinkHttp"),c+=String.fromCodePoint(y),l.consume(y),h):a(y)}function h(y){if(be(y)&&c.length<5)return c+=String.fromCodePoint(y),l.consume(y),h;if(y===58){const E=c.toLowerCase();if(E==="http"||E==="https")return l.consume(y),p}return a(y)}function p(y){return y===47?(l.consume(y),m?d:(m=!0,p)):a(y)}function d(y){return y===null||tr(y)||qn(y)||Sl(y)||rr(y)?a(y):l.attempt(xg,l.attempt(Tg,_),a)(y)}function _(y){return l.exit("literalAutolinkHttp"),l.exit("literalAutolink"),u(y)}}function $x(l,u,a){let r=0;return c;function c(f){return(f===87||f===119)&&r<3?(r++,l.consume(f),c):f===46&&r===3?(l.consume(f),m):a(f)}function m(f){return f===null?a(f):u(f)}}function Px(l,u,a){let r,c,m;return f;function f(d){return d===46||d===95?l.check(Sg,p,h)(d):d===null||qn(d)||Sl(d)||d!==45&&rr(d)?p(d):(m=!0,l.consume(d),f)}function h(d){return d===95?r=!0:(c=r,r=void 0),l.consume(d),f}function p(d){return c||r||!m?a(d):u(d)}}function nT(l,u){let a=0,r=0;return c;function c(f){return f===40?(a++,l.consume(f),c):f===41&&r<a?m(f):f===33||f===34||f===38||f===39||f===41||f===42||f===44||f===46||f===58||f===59||f===60||f===63||f===93||f===95||f===126?l.check(Sg,u,m)(f):f===null||qn(f)||Sl(f)?u(f):(l.consume(f),c)}function m(f){return f===41&&r++,l.consume(f),c}}function eT(l,u,a){return r;function r(h){return h===33||h===34||h===39||h===41||h===42||h===44||h===46||h===58||h===59||h===63||h===95||h===126?(l.consume(h),r):h===38?(l.consume(h),m):h===93?(l.consume(h),c):h===60||h===null||qn(h)||Sl(h)?u(h):a(h)}function c(h){return h===null||h===40||h===91||qn(h)||Sl(h)?u(h):r(h)}function m(h){return be(h)?f(h):a(h)}function f(h){return h===59?(l.consume(h),r):be(h)?(l.consume(h),f):a(h)}}function tT(l,u,a){return r;function r(m){return l.consume(m),c}function c(m){return pe(m)?a(m):u(m)}}function zg(l){return l===null||l===40||l===42||l===95||l===91||l===93||l===126||qn(l)}function Rg(l){return!be(l)}function wg(l){return!(l===47||rc(l))}function rc(l){return l===43||l===45||l===46||l===95||pe(l)}function Ac(l){let u=l.length,a=!1;for(;u--;){const r=l[u][1];if((r.type==="labelLink"||r.type==="labelImage")&&!r._balanced){a=!0;break}if(r._gfmAutolinkLiteralWalkedInto){a=!1;break}}return l.length>0&&!a&&(l[l.length-1][1]._gfmAutolinkLiteralWalkedInto=!0),a}const lT={tokenize:fT,partial:!0};function iT(){return{document:{91:{name:"gfmFootnoteDefinition",tokenize:sT,continuation:{tokenize:oT},exit:cT}},text:{91:{name:"gfmFootnoteCall",tokenize:rT},93:{name:"gfmPotentialFootnoteCall",add:"after",tokenize:aT,resolveTo:uT}}}}function aT(l,u,a){const r=this;let c=r.events.length;const m=r.parser.gfmFootnotes||(r.parser.gfmFootnotes=[]);let f;for(;c--;){const p=r.events[c][1];if(p.type==="labelImage"){f=p;break}if(p.type==="gfmFootnoteCall"||p.type==="labelLink"||p.type==="label"||p.type==="image"||p.type==="link")break}return h;function h(p){if(!f||!f._balanced)return a(p);const d=lt(r.sliceSerialize({start:f.end,end:r.now()}));return d.codePointAt(0)!==94||!m.includes(d.slice(1))?a(p):(l.enter("gfmFootnoteCallLabelMarker"),l.consume(p),l.exit("gfmFootnoteCallLabelMarker"),u(p))}}function uT(l,u){let a=l.length;for(;a--;)if(l[a][1].type==="labelImage"&&l[a][0]==="enter"){l[a][1];break}l[a+1][1].type="data",l[a+3][1].type="gfmFootnoteCallLabelMarker";const r={type:"gfmFootnoteCall",start:Object.assign({},l[a+3][1].start),end:Object.assign({},l[l.length-1][1].end)},c={type:"gfmFootnoteCallMarker",start:Object.assign({},l[a+3][1].end),end:Object.assign({},l[a+3][1].end)};c.end.column++,c.end.offset++,c.end._bufferIndex++;const m={type:"gfmFootnoteCallString",start:Object.assign({},c.end),end:Object.assign({},l[l.length-1][1].start)},f={type:"chunkString",contentType:"string",start:Object.assign({},m.start),end:Object.assign({},m.end)},h=[l[a+1],l[a+2],["enter",r,u],l[a+3],l[a+4],["enter",c,u],["exit",c,u],["enter",m,u],["enter",f,u],["exit",f,u],["exit",m,u],l[l.length-2],l[l.length-1],["exit",r,u]];return l.splice(a,l.length-a+1,...h),l}function rT(l,u,a){const r=this,c=r.parser.gfmFootnotes||(r.parser.gfmFootnotes=[]);let m=0,f;return h;function h(y){return l.enter("gfmFootnoteCall"),l.enter("gfmFootnoteCallLabelMarker"),l.consume(y),l.exit("gfmFootnoteCallLabelMarker"),p}function p(y){return y!==94?a(y):(l.enter("gfmFootnoteCallMarker"),l.consume(y),l.exit("gfmFootnoteCallMarker"),l.enter("gfmFootnoteCallString"),l.enter("chunkString").contentType="string",d)}function d(y){if(m>999||y===93&&!f||y===null||y===91||qn(y))return a(y);if(y===93){l.exit("chunkString");const E=l.exit("gfmFootnoteCallString");return c.includes(lt(r.sliceSerialize(E)))?(l.enter("gfmFootnoteCallLabelMarker"),l.consume(y),l.exit("gfmFootnoteCallLabelMarker"),l.exit("gfmFootnoteCall"),u):a(y)}return qn(y)||(f=!0),m++,l.consume(y),y===92?_:d}function _(y){return y===91||y===92||y===93?(l.consume(y),m++,d):d(y)}}function sT(l,u,a){const r=this,c=r.parser.gfmFootnotes||(r.parser.gfmFootnotes=[]);let m,f=0,h;return p;function p(z){return l.enter("gfmFootnoteDefinition")._container=!0,l.enter("gfmFootnoteDefinitionLabel"),l.enter("gfmFootnoteDefinitionLabelMarker"),l.consume(z),l.exit("gfmFootnoteDefinitionLabelMarker"),d}function d(z){return z===94?(l.enter("gfmFootnoteDefinitionMarker"),l.consume(z),l.exit("gfmFootnoteDefinitionMarker"),l.enter("gfmFootnoteDefinitionLabelString"),l.enter("chunkString").contentType="string",_):a(z)}function _(z){if(f>999||z===93&&!h||z===null||z===91||qn(z))return a(z);if(z===93){l.exit("chunkString");const I=l.exit("gfmFootnoteDefinitionLabelString");return m=lt(r.sliceSerialize(I)),l.enter("gfmFootnoteDefinitionLabelMarker"),l.consume(z),l.exit("gfmFootnoteDefinitionLabelMarker"),l.exit("gfmFootnoteDefinitionLabel"),E}return qn(z)||(h=!0),f++,l.consume(z),z===92?y:_}function y(z){return z===91||z===92||z===93?(l.consume(z),f++,_):_(z)}function E(z){return z===58?(l.enter("definitionMarker"),l.consume(z),l.exit("definitionMarker"),c.includes(m)||c.push(m),Cn(l,b,"gfmFootnoteDefinitionWhitespace")):a(z)}function b(z){return u(z)}}function oT(l,u,a){return l.check(Ca,u,l.attempt(lT,u,a))}function cT(l){l.exit("gfmFootnoteDefinition")}function fT(l,u,a){const r=this;return Cn(l,c,"gfmFootnoteDefinitionIndent",5);function c(m){const f=r.events[r.events.length-1];return f&&f[1].type==="gfmFootnoteDefinitionIndent"&&f[2].sliceSerialize(f[1],!0).length===4?u(m):a(m)}}function mT(l){let a=(l||{}).singleTilde;const r={name:"strikethrough",tokenize:m,resolveAll:c};return a==null&&(a=!0),{text:{126:r},insideSpan:{null:[r]},attentionMarkers:{null:[126]}};function c(f,h){let p=-1;for(;++p<f.length;)if(f[p][0]==="enter"&&f[p][1].type==="strikethroughSequenceTemporary"&&f[p][1]._close){let d=p;for(;d--;)if(f[d][0]==="exit"&&f[d][1].type==="strikethroughSequenceTemporary"&&f[d][1]._open&&f[p][1].end.offset-f[p][1].start.offset===f[d][1].end.offset-f[d][1].start.offset){f[p][1].type="strikethroughSequence",f[d][1].type="strikethroughSequence";const _={type:"strikethrough",start:Object.assign({},f[d][1].start),end:Object.assign({},f[p][1].end)},y={type:"strikethroughText",start:Object.assign({},f[d][1].end),end:Object.assign({},f[p][1].start)},E=[["enter",_,h],["enter",f[d][1],h],["exit",f[d][1],h],["enter",y,h]],b=h.parser.constructs.insideSpan.null;b&&Xe(E,E.length,0,sr(b,f.slice(d+1,p),h)),Xe(E,E.length,0,[["exit",y,h],["enter",f[p][1],h],["exit",f[p][1],h],["exit",_,h]]),Xe(f,d-1,p-d+3,E),p=d+E.length-2;break}}for(p=-1;++p<f.length;)f[p][1].type==="strikethroughSequenceTemporary"&&(f[p][1].type="data");return f}function m(f,h,p){const d=this.previous,_=this.events;let y=0;return E;function E(z){return d===126&&_[_.length-1][1].type!=="characterEscape"?p(z):(f.enter("strikethroughSequenceTemporary"),b(z))}function b(z){const I=bi(d);if(z===126)return y>1?p(z):(f.consume(z),y++,b);if(y<2&&!a)return p(z);const Y=f.exit("strikethroughSequenceTemporary"),O=bi(z);return Y._open=!O||O===2&&!!I,Y._close=!I||I===2&&!!O,h(z)}}}class dT{constructor(){this.map=[]}add(u,a,r){hT(this,u,a,r)}consume(u){if(this.map.sort(function(m,f){return m[0]-f[0]}),this.map.length===0)return;let a=this.map.length;const r=[];for(;a>0;)a-=1,r.push(u.slice(this.map[a][0]+this.map[a][1]),this.map[a][2]),u.length=this.map[a][0];r.push(u.slice()),u.length=0;let c=r.pop();for(;c;){for(const m of c)u.push(m);c=r.pop()}this.map.length=0}}function hT(l,u,a,r){let c=0;if(!(a===0&&r.length===0)){for(;c<l.map.length;){if(l.map[c][0]===u){l.map[c][1]+=a,l.map[c][2].push(...r);return}c+=1}l.map.push([u,a,r])}}function pT(l,u){let a=!1;const r=[];for(;u<l.length;){const c=l[u];if(a){if(c[0]==="enter")c[1].type==="tableContent"&&r.push(l[u+1][1].type==="tableDelimiterMarker"?"left":"none");else if(c[1].type==="tableContent"){if(l[u-1][1].type==="tableDelimiterMarker"){const m=r.length-1;r[m]=r[m]==="left"?"center":"right"}}else if(c[1].type==="tableDelimiterRow")break}else c[0]==="enter"&&c[1].type==="tableDelimiterRow"&&(a=!0);u+=1}return r}function gT(){return{flow:{null:{name:"table",tokenize:yT,resolveAll:_T}}}}function yT(l,u,a){const r=this;let c=0,m=0,f;return h;function h(w){let nn=r.events.length-1;for(;nn>-1;){const ln=r.events[nn][1].type;if(ln==="lineEnding"||ln==="linePrefix")nn--;else break}const P=nn>-1?r.events[nn][1].type:null,un=P==="tableHead"||P==="tableRow"?B:p;return un===B&&r.parser.lazy[r.now().line]?a(w):un(w)}function p(w){return l.enter("tableHead"),l.enter("tableRow"),d(w)}function d(w){return w===124||(f=!0,m+=1),_(w)}function _(w){return w===null?a(w):dn(w)?m>1?(m=0,r.interrupt=!0,l.exit("tableRow"),l.enter("lineEnding"),l.consume(w),l.exit("lineEnding"),b):a(w):kn(w)?Cn(l,_,"whitespace")(w):(m+=1,f&&(f=!1,c+=1),w===124?(l.enter("tableCellDivider"),l.consume(w),l.exit("tableCellDivider"),f=!0,_):(l.enter("data"),y(w)))}function y(w){return w===null||w===124||qn(w)?(l.exit("data"),_(w)):(l.consume(w),w===92?E:y)}function E(w){return w===92||w===124?(l.consume(w),y):y(w)}function b(w){return r.interrupt=!1,r.parser.lazy[r.now().line]?a(w):(l.enter("tableDelimiterRow"),f=!1,kn(w)?Cn(l,z,"linePrefix",r.parser.constructs.disable.null.includes("codeIndented")?void 0:4)(w):z(w))}function z(w){return w===45||w===58?Y(w):w===124?(f=!0,l.enter("tableCellDivider"),l.consume(w),l.exit("tableCellDivider"),I):mn(w)}function I(w){return kn(w)?Cn(l,Y,"whitespace")(w):Y(w)}function Y(w){return w===58?(m+=1,f=!0,l.enter("tableDelimiterMarker"),l.consume(w),l.exit("tableDelimiterMarker"),O):w===45?(m+=1,O(w)):w===null||dn(w)?on(w):mn(w)}function O(w){return w===45?(l.enter("tableDelimiterFiller"),F(w)):mn(w)}function F(w){return w===45?(l.consume(w),F):w===58?(f=!0,l.exit("tableDelimiterFiller"),l.enter("tableDelimiterMarker"),l.consume(w),l.exit("tableDelimiterMarker"),q):(l.exit("tableDelimiterFiller"),q(w))}function q(w){return kn(w)?Cn(l,on,"whitespace")(w):on(w)}function on(w){return w===124?z(w):w===null||dn(w)?!f||c!==m?mn(w):(l.exit("tableDelimiterRow"),l.exit("tableHead"),u(w)):mn(w)}function mn(w){return a(w)}function B(w){return l.enter("tableRow"),D(w)}function D(w){return w===124?(l.enter("tableCellDivider"),l.consume(w),l.exit("tableCellDivider"),D):w===null||dn(w)?(l.exit("tableRow"),u(w)):kn(w)?Cn(l,D,"whitespace")(w):(l.enter("data"),K(w))}function K(w){return w===null||w===124||qn(w)?(l.exit("data"),D(w)):(l.consume(w),w===92?tn:K)}function tn(w){return w===92||w===124?(l.consume(w),K):K(w)}}function _T(l,u){let a=-1,r=!0,c=0,m=[0,0,0,0],f=[0,0,0,0],h=!1,p=0,d,_,y;const E=new dT;for(;++a<l.length;){const b=l[a],z=b[1];b[0]==="enter"?z.type==="tableHead"?(h=!1,p!==0&&(xp(E,u,p,d,_),_=void 0,p=0),d={type:"table",start:Object.assign({},z.start),end:Object.assign({},z.end)},E.add(a,0,[["enter",d,u]])):z.type==="tableRow"||z.type==="tableDelimiterRow"?(r=!0,y=void 0,m=[0,0,0,0],f=[0,a+1,0,0],h&&(h=!1,_={type:"tableBody",start:Object.assign({},z.start),end:Object.assign({},z.end)},E.add(a,0,[["enter",_,u]])),c=z.type==="tableDelimiterRow"?2:_?3:1):c&&(z.type==="data"||z.type==="tableDelimiterMarker"||z.type==="tableDelimiterFiller")?(r=!1,f[2]===0&&(m[1]!==0&&(f[0]=f[1],y=nr(E,u,m,c,void 0,y),m=[0,0,0,0]),f[2]=a)):z.type==="tableCellDivider"&&(r?r=!1:(m[1]!==0&&(f[0]=f[1],y=nr(E,u,m,c,void 0,y)),m=f,f=[m[1],a,0,0])):z.type==="tableHead"?(h=!0,p=a):z.type==="tableRow"||z.type==="tableDelimiterRow"?(p=a,m[1]!==0?(f[0]=f[1],y=nr(E,u,m,c,a,y)):f[1]!==0&&(y=nr(E,u,f,c,a,y)),c=0):c&&(z.type==="data"||z.type==="tableDelimiterMarker"||z.type==="tableDelimiterFiller")&&(f[3]=a)}for(p!==0&&xp(E,u,p,d,_),E.consume(u.events),a=-1;++a<u.events.length;){const b=u.events[a];b[0]==="enter"&&b[1].type==="table"&&(b[1]._align=pT(u.events,a))}return l}function nr(l,u,a,r,c,m){const f=r===1?"tableHeader":r===2?"tableDelimiter":"tableData",h="tableContent";a[0]!==0&&(m.end=Object.assign({},yi(u.events,a[0])),l.add(a[0],0,[["exit",m,u]]));const p=yi(u.events,a[1]);if(m={type:f,start:Object.assign({},p),end:Object.assign({},p)},l.add(a[1],0,[["enter",m,u]]),a[2]!==0){const d=yi(u.events,a[2]),_=yi(u.events,a[3]),y={type:h,start:Object.assign({},d),end:Object.assign({},_)};if(l.add(a[2],0,[["enter",y,u]]),r!==2){const E=u.events[a[2]],b=u.events[a[3]];if(E[1].end=Object.assign({},b[1].end),E[1].type="chunkText",E[1].contentType="text",a[3]>a[2]+1){const z=a[2]+1,I=a[3]-a[2]-1;l.add(z,I,[])}}l.add(a[3]+1,0,[["exit",y,u]])}return c!==void 0&&(m.end=Object.assign({},yi(u.events,c)),l.add(c,0,[["exit",m,u]]),m=void 0),m}function xp(l,u,a,r,c){const m=[],f=yi(u.events,a);c&&(c.end=Object.assign({},f),m.push(["exit",c,u])),r.end=Object.assign({},f),m.push(["exit",r,u]),l.add(a+1,0,m)}function yi(l,u){const a=l[u],r=a[0]==="enter"?"start":"end";return a[1][r]}const vT={name:"tasklistCheck",tokenize:ET};function bT(){return{text:{91:vT}}}function ET(l,u,a){const r=this;return c;function c(p){return r.previous!==null||!r._gfmTasklistFirstContentOfListItem?a(p):(l.enter("taskListCheck"),l.enter("taskListCheckMarker"),l.consume(p),l.exit("taskListCheckMarker"),m)}function m(p){return qn(p)?(l.enter("taskListCheckValueUnchecked"),l.consume(p),l.exit("taskListCheckValueUnchecked"),f):p===88||p===120?(l.enter("taskListCheckValueChecked"),l.consume(p),l.exit("taskListCheckValueChecked"),f):a(p)}function f(p){return p===93?(l.enter("taskListCheckMarker"),l.consume(p),l.exit("taskListCheckMarker"),l.exit("taskListCheck"),h):a(p)}function h(p){return dn(p)?u(p):kn(p)?l.check({tokenize:xT},u,a)(p):a(p)}}function xT(l,u,a){return Cn(l,r,"whitespace");function r(c){return c===null?a(c):u(c)}}function TT(l){return Xp([Zx(),iT(),mT(l),gT(),bT()])}const ST={};function kT(l){const u=this,a=l||ST,r=u.data(),c=r.micromarkExtensions||(r.micromarkExtensions=[]),m=r.fromMarkdownExtensions||(r.fromMarkdownExtensions=[]),f=r.toMarkdownExtensions||(r.toMarkdownExtensions=[]);c.push(TT(a)),m.push(Vx()),f.push(Yx(a))}const AT=`---
id: 00-introduction
title: "一切的起点"
subtitle: "一份循序渐进的微信底层架构与机制分析"
articleRole: main
---

# 封闭的生态

一切开始于一个平常的午后

看着屏幕上那个熟悉的绿色图标，心里突然冒出一个念头：这一年，我到底都在和谁聊天？那些没日没夜发出去的几十万条消息，最后都去哪了？

我凭着记忆去搜曾经用过的导出软件，却发现许多项目已经是一片空白。作者大多删库跑路，仅存的几个，也因不可抗力永远停在了旧版本。随着微信的不断迭代，曾经的留痕和解析工具接连失效，哪怕是有备份的旧版本，也无法解密 4.0 的新数据

在这个拥有十亿用户的国民级应用面前，横亘在我们和回忆之间的，是近乎黑盒的底层机制、错综复杂的加密协议，以及长达十数年不断堆砌的架构壁垒。你会发现，当人类创造了这些庞杂的数字秩序与规则以后，我们反而连自己的记忆都失去了访问权

也许那个时候的我只想做点什么，来抓住那些如流水般逝去的日子，哪怕只是在坚不可摧的围栏上敲开一道缝隙。于是，[Echotrace](https://github.com/ycccccccy/echotrace) 和 [WeFlow](https://github.com/hicccc77/WeFlow) 诞生了

它的初衷很纯粹：在一片封闭的生态中，为那些珍视回忆的人，拼凑出一条找回记忆的小径。从寻找存储目录，到逆向解构庞杂的数据库结构；从研究先前版本的加密手段，到一步步揭开那些遗留的协议拼图。我们所做的，仅仅是一场缓慢、笨拙，却又无比执着的数字考古

近期看到了种种关于分析工具被下架的纷争，很庆幸我们的记录依然留存。但之后呢？也许未来的某一天，官方再次升级了底层架构，导致所有的分析代码彻底失效。那些努力复原的机制，也会像其他同类项目一样，突然淡出大家的视野。

其实，如果这个项目的结局注定是失效、是消亡、是归于死寂，那或许这更说明，只有“去解析”的这个过程才是最重要的。这是在庞大的系统面前，我们唯一能够自己改变的事

人与人的相遇也是如此。我们总在向前走，不断遇到新的人，也不断和旧的人告别。但就像这些被解析出的数据一样，每个出现的人，都会在我们的生命中留下痕迹。当你看人类的情感、悲欢离合、爱恨情仇，最后都只被压缩在一个小小的数据库里时，相遇的意义到底是什么？

或许就在于我们被彼此改变的那部分。那些共同经历的点滴，早已代替了具体的对话，永远留在了我们身上。

代码和记录只是记忆的载体，就算未来的某一天，我们真的再也无法解析出最新的数据，我们失去的也不过是那十几张冷冰冰的数据表。而我们真正留恋的，那个愿意陪你聊到深夜的人，以及那个在对话框里毫无保留的自己，早已经脱离了数据，留在了我们的生命里。相比去破解一切未知的代码，留住眼前这些鲜活的记忆，或许更重要一点。

所以，哪怕这份 [WeFlow](https://github.com/hicccc77/WeFlow) 最终会归于寂静，哪怕它有一天会被彻底抹除，它的使命也已经达成了。它陪许多人回过头看了一眼，让大家在快节奏的时代里，短暂地打捞起了那些被遗忘的瞬间

而这个网站存在的意义，不仅是作为这趟旅程的见证，更是为了给后来者留下一些脚印。这里记录了我们整理的数据库结构、逆向解析的思路以及我们研究过的加密逻辑。

如果在未来的某一天，又有谁想在那堵高墙上重新凿开一道缝隙，我希望我们所记录的信息，能让他们少走一些弯路，不必再面对一片空白的荒芜

# 阅读指引

推荐通过下方的 **“下一篇”** 获取沉浸式的线性阅读体验。亦可通过左侧的**导航侧边栏**随时跳转，或利用顶部的**全局搜索**精确寻找你所需要的内容
`,zT=`---
id: wechat-db-message
title: message_*.db 字段详解
subtitle: 消息分片字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# message_*.db 字段详解

## 数据库作用

存储单聊与群聊会话的结构化消息文本、元数据，是消息的核心存储库

## 表与字段

### \`Msg_*\`

> 说明 \`Msg_*\` 表名由会话标识（即wxid或chatroomid）经过MD5生成，即结构为：Msg_<md5>，每张表承载一个会话的部分消息流，和一个人的聊天信息可能分布在每一个message_*.db文件中,但表名字是相同的

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#message-x-values) | INTEGER 主键 | 消息本地主键 会话内核心定位键 |
| [server_id](#message-x-values) | INTEGER 普通索引 | 服务端消息 ID 用于云端对账与回补 |
| [local_type](#message-x-values) | INTEGER 普通索引 | 消息类型编码 如文本 图片 语音 视频 表情 |
| [sort_seq](#message-x-values) | INTEGER 普通索引 | 全局排序序列 跨分表聚合时优先使用 |
| [real_sender_id](#message-x-values) | INTEGER 普通索引 | 真实发送者 rowid 关联 \`Name2Id.rowid\` |
| [create_time](#message-x-values) | INTEGER | 消息创建时间戳 |
| [status](#message-x-values) | INTEGER | 消息状态值 反映发送生命周期 |
| [upload_status](#message-x-values) | INTEGER | 上传状态值 |
| [download_status](#message-x-values) | INTEGER | 下载状态值 |
| [server_seq](#message-x-values) | INTEGER | 服务端同步序列号 |
| [origin_source](#message-x-values) | INTEGER | 来源状态位 |
| [source](#message-x-values) | TEXT | 来源文本 记录消息来源上下文 |
| [message_content](#message-x-values) | TEXT | 原始消息内容 |
| [compress_content](#message-x-values) | TEXT | 压缩消息内容 常用于富文本载荷 |
| [packed_info_data](#message-x-values) | BLOB | 微信内部扩展字段 |
| [WCDB_CT_message_content](#message-x-values) | INTEGER 默认 NULL | 微信内部扩展字段 |
| [WCDB_CT_source](#message-x-values) | INTEGER 默认 NULL | 微信内部扩展字段 |


### \`Name2Id\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [user_name](#name2id-values) | TEXT 主键 唯一索引 | 用户名到 rowid 的映射键 供 \`real_sender_id\` 与 \`chat_name_id\` 反查 |
| [is_session](#name2id-values) | INTEGER | 会话标记 区分会话键与普通用户键 |


### \`TimeStamp\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [timestamp](#timestamp-values) | INTEGER | 消息库时间游标 用于增量同步边界 |


### \`SendInfo\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [chat_name_id](#sendinfo-values) | INTEGER 唯一索引 | 会话 rowid |
| [msg_local_id](#sendinfo-values) | INTEGER 唯一索引 | 消息 local_id |


### \`DeleteInfo\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [chat_name_id](#deleteinfo-values) | INTEGER 唯一索引 普通索引 | 会话 rowid |
| [delete_table_name](#deleteinfo-values) | TEXT 唯一索引 普通索引 | 删除记录对应的目标表名 |


### \`DeleteResInfo\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#deleteresinfo-values) | INTEGER 主键 | 删除资源记录主键 |
| [session_name_id](#deleteresinfo-values) | INTEGER 普通索引 | 会话 rowid |
| [msg_create_time](#deleteresinfo-values) | INTEGER 普通索引 | 原消息创建时间 |
| [msg_local_id](#deleteresinfo-values) | INTEGER 普通索引 | 原消息 local_id |
| [res_path](#deleteresinfo-values) | TEXT | 被删除资源的文件路径 |


### \`HistoryAddMsgInfo\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [session_name_id](#historyaddmsginfo-values) | INTEGER 联合主键 唯一索引 | 会话 rowid |
| [history_id](#historyaddmsginfo-values) | INTEGER 联合主键 唯一索引 | 历史批次 ID |
| [server_id](#historyaddmsginfo-values) | INTEGER 联合主键 唯一索引 | 服务端消息 ID |
| [is_revoke](#historyaddmsginfo-values) | INTEGER | 历史消息撤回标记 |


### \`HistorySysMsgInfo\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [session_name_id](#historysysmsginfo-values) | INTEGER 联合主键 唯一索引 | 会话 rowid |
| [history_id](#historysysmsginfo-values) | INTEGER 联合主键 唯一索引 | 历史批次 ID |
| [server_id](#historysysmsginfo-values) | INTEGER 联合主键 唯一索引 | 服务端系统消息 ID |
| [is_revoke](#historysysmsginfo-values) | INTEGER | 系统消息撤回标记 |


### \`wcdb_builtin_compression_record\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tableName](#wcdbbuiltincompressionrecord-values) | TEXT 主键 非空 唯一索引 | 压缩配置对应表名 |
| [columns](#wcdbbuiltincompressionrecord-values) | TEXT 非空 | 参与压缩的列集合 |
| [rowid](#wcdbbuiltincompressionrecord-values) | INTEGER | 压缩记录行标识 |

## 字段取值详解

#### message-x-values
对应表 \`Msg_*）\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 会话内系统自动生成的递增式正整数主键 | 单会话消息主键 |
| server_id | \`>0\` 常见 | 服务端消息主键 用于云端对账 |
| local_type | \`1\` | 文本消息 |
| local_type | \`3\` | 图片消息 |
| local_type | \`34\` | 语音消息 |
| local_type | \`42\` | 名片消息 |
| local_type | \`43\` | 视频消息 |
| local_type | \`47\` | 动画表情消息 |
| local_type | \`48\` | 位置消息 |
| local_type | \`49\` | AppMsg 容器消息 需再看 XML 子类型 |
| local_type | \`50\` | 通话消息 |
| local_type | \`10000\` | 系统消息 |
| local_type | \`244813135921\` | 引用消息 |
| local_type | \`266287972401\` | 拍一拍消息 |
| local_type | \`81604378673\` | 聊天记录消息 |
| local_type | \`154618822705\` | 小程序消息 |
| local_type | \`8594229559345\` | 红包消息 |
| local_type | \`8589934592049\` | 转账消息 |
| local_type | \`34359738417\` \`103079215153\` \`25769803825\` | 文件消息 |
| sort_seq | \`>0\` | 全局排序主键 毫秒序列 |
| sort_seq | 缺失时回退 \`create_time * 1000\` | 统一跨分片排序 |
| real_sender_id | \`real_sender_id == myRowId\` | 当前账号发送 |
| real_sender_id | 其他 rowid | 他人发送 |
| create_time | 记录事件发生的 Unix 时间戳数值（秒级） | 消息发生时间 |
| status | 微信内部扩展字段 | 发送生命周期状态枚举 |
| upload_status | 微信内部扩展字段 | 上传状态枚举 |
| download_status | 微信内部扩展字段 | 下载状态枚举 |
| server_seq | 递增序列 | 服务端同步序列 |
| origin_source | 微信内部扩展字段 | 来源状态位 |
| source | 标准字符串形式的文本内容 | 来源描述文本 |
| message_content | XML 中 \`<type>2000</type>\` | 转账消息 |
| message_content | XML 中 \`<type>2001</type>\` | 红包消息 |
| message_content | XML 中 \`<type>3</type>\` | 音乐消息 |
| message_content | XML 中 \`<type>5</type>\` 或 \`<type>49</type>\` | 链接消息 |
| message_content | XML 中 \`<type>6</type>\` | 文件消息 |
| message_content | XML 中 \`<type>19</type>\` | 聊天记录消息 |
| message_content | XML 中 \`<type>33</type>\` 或 \`<type>36</type>\` | 小程序消息 |
| message_content | XML 中 \`<type>51</type>\` | 视频号消息 |
| message_content | XML 中 \`<type>57</type>\` | 引用回复消息 |
| message_content | XML 中 \`<type>87</type>\` | 群公告消息 |
| message_content | XML 中 \`<type>115</type>\` | 礼物消息 |
| message_content | 通话 XML \`<room_type>0</room_type>\` | 视频通话 |
| message_content | 通话 XML \`<room_type>1</room_type>\` | 语音通话 |
| message_content | 转账 XML \`<paysubtype>1</paysubtype>\` | 发起侧转账 |
| message_content | 转账 XML \`<paysubtype>3</paysubtype>\` | 收款侧转账 |
| compress_content | XML 或压缩载荷文本 | 富文本和结构化内容容器 |
| packed_info_data | 微信内部扩展字段 | 微信内部扩展字段 |
| WCDB_CT_message_content | 微信内部扩展字段 | 微信内部扩展字段 |
| WCDB_CT_source | 微信内部扩展字段 | 微信内部扩展字段 |

#### name2id-values
对应表 \`Name2Id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| user_name | 唯一文本 | 用户名到 rowid 的映射 |
| is_session | 微信内部扩展字段 | 会话键标记枚举 |

#### timestamp-values
对应表 \`TimeStamp\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| timestamp | 记录事件发生的 Unix 时间戳数值 | 消息库增量同步游标 |

#### sendinfo-values
对应表 \`SendInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| chat_name_id | 命中会话 rowid | 发送关联会话键 |
| msg_local_id | 命中消息 local_id | 发送关联消息键 |

#### deleteinfo-values
对应表 \`DeleteInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| chat_name_id | 命中会话 rowid | 删除记录归属会话 |
| delete_table_name | 表名文本 | 删除记录作用目标表 |

#### deleteresinfo-values
对应表 \`DeleteResInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 删除资源记录主键 |
| session_name_id | 会话 rowid | 资源归属会话 |
| msg_create_time | 记录事件发生的 Unix 时间戳数值 | 原消息时间 |
| msg_local_id | 消息 local_id | 原消息主键 |
| res_path | 文件路径文本 | 被删除资源路径 |

#### historyaddmsginfo-values
对应表 \`HistoryAddMsgInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| session_name_id | 会话 rowid | 历史补偿归属会话 |
| history_id | 批次号 | 历史补偿批次 |
| server_id | 服务端消息 ID | 历史消息主键 |
| is_revoke | 微信内部扩展字段 | 撤回标记枚举 |

#### historysysmsginfo-values
对应表 \`HistorySysMsgInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| session_name_id | 会话 rowid | 历史系统消息归属会话 |
| history_id | 批次号 | 历史系统消息批次 |
| server_id | 服务端系统消息 ID | 历史系统消息主键 |
| is_revoke | 微信内部扩展字段 | 撤回标记枚举 |

#### wcdbbuiltincompressionrecord-values
对应表 \`wcdb_builtin_compression_record\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tableName | 表名文本 | 压缩配置作用对象 |
| columns | 列名集合文本 | 参与压缩字段集合 |
| rowid | 系统自动生成的递增式正整数主键 | 压缩配置记录键 |
`,RT=`---
id: wechat-db-session
title: session.db 字段详解
subtitle: 会话与未读状态字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# session.db 字段详解

## 数据库作用

会话列表的信息记录，记录了每个会话的基本信息，包括会话类型、未读消息数、最近消息时间等

## 表与字段

### \`SessionTable\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#sessiontable-values) | TEXT 主键 唯一索引 | 会话唯一标识 单聊 群聊 公众号都以该键组织 |
| [type](#sessiontable-values) | INTEGER 普通索引 | 会话类型编码 用于会话分组与筛选 |
| [unread_count](#sessiontable-values) | INTEGER | 会话当前未读计数 |
| [unread_first_msg_srv_id](#sessiontable-values) | INTEGER | 当前未读区间首条消息的服务端 ID |
| [is_hidden](#sessiontable-values) | INTEGER | 会话隐藏标记 控制是否在主列表展示 |
| [summary](#sessiontable-values) | TEXT | 会话摘要文本 通常显示最近一条消息预览 |
| [draft](#sessiontable-values) | TEXT | 输入框草稿内容 |
| [status](#sessiontable-values) | INTEGER | 会话状态位 记录置顶等会话状态 |
| [last_timestamp](#sessiontable-values) | INTEGER | 最近消息时间戳 |
| [sort_timestamp](#sessiontable-values) | INTEGER | 会话排序时间戳 会话列表主排序键 |
| [last_clear_unread_timestamp](#sessiontable-values) | INTEGER | 最近一次清空未读的时间戳 |
| [last_msg_locald_id](#sessiontable-values) | INTEGER | 最近消息的本地 local_id 指针 |
| [last_msg_type](#sessiontable-values) | INTEGER | 最近消息主类型 |
| [last_msg_sub_type](#sessiontable-values) | INTEGER | 最近消息子类型 |
| [last_msg_sender](#sessiontable-values) | TEXT 普通索引 | 最近消息发送方标识 |
| [last_sender_display_name](#sessiontable-values) | TEXT | 最近发送方展示名缓存 |
| [last_msg_ext_type](#sessiontable-values) | INTEGER | 最近消息扩展类型 |
| [unread_first_pat_msg_local_id](#sessiontable-values) | INTEGER | 未读拍一拍首条 local_id |
| [unread_first_pat_msg_sort_seq](#sessiontable-values) | INTEGER | 未读拍一拍首条 sort_seq |


### \`Name2Id\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [user_name](#name2id-values) | TEXT 主键 唯一索引 | 会话标识到 rowid 的映射键 为未读等子表提供整型外键 |


### \`SessionUnreadListTable_1\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username_id](#sessionunreadlisttable1-values) | INTEGER 联合主键 唯一索引 普通索引 | 会话 rowid |
| [server_id](#sessionunreadlisttable1-values) | INTEGER 联合主键 唯一索引 | 未读消息服务端 ID |
| [create_time](#sessionunreadlisttable1-values) | INTEGER 普通索引 | 未读消息时间戳 用于未读区间排序 |


### \`SessionUnreadStatTable_1\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username_id](#sessionunreadstattable1-values) | INTEGER 主键 | 会话 rowid |
| [unread_stat](#sessionunreadstattable1-values) | INTEGER | 未读统计状态值 汇总未读计数或状态位 |


### \`SessionDeleteTable\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#sessiondeletetable-values) | TEXT 主键 唯一索引 | 被删除会话标识 |
| [delete_time](#sessiondeletetable-values) | INTEGER | 删除时间戳 |


### \`SessionNoContactInfoTable\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#sessionnocontactinfotable-values) | TEXT 主键 唯一索引 | 无联系人资料的会话标识 |
| [session_title](#sessionnocontactinfotable-values) | TEXT | 该类会话的兜底标题文本 |

## 字段取值详解

#### sessiontable-values
对应表 \`SessionTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 以 \`@chatroom\` 结尾 | 群会话标识 |
| username | 以 \`gh_\` 开头 | 公众号会话标识 |
| username | 其他常规值 | 单聊或系统会话标识 |
| type | 微信内部扩展字段 | 会话类型枚举 |
| unread_count | \`0\` | 当前无未读 |
| unread_count | \`>0\` | 当前存在未读 |
| unread_first_msg_srv_id | \`>0\` 常见 | 未读区间首条消息服务端 ID |
| is_hidden | \`1\` | 会话在主列表隐藏 |
| is_hidden | \`0\` | 会话在主列表可见 |
| summary | 标准字符串形式的文本内容 | 会话最近摘要 |
| draft | 非空文本 | 输入框草稿内容 |
| status | 微信内部扩展字段 | 会话状态位组合 |
| last_timestamp | 记录事件发生的 Unix 时间戳数值 | 最近消息时间 |
| sort_timestamp | 系统使用该数值进行降序排列，数值越大在界面中展示越靠前 | 会话列表主排序键 |
| last_clear_unread_timestamp | 记录事件发生的 Unix 时间戳数值 | 最近清空未读时间 |
| last_msg_locald_id | \`>0\` 常见 | 最近消息 local_id 指针 |
| last_msg_type | \`1\` | 最近消息为文本 |
| last_msg_type | \`3\` | 最近消息为图片 |
| last_msg_type | \`34\` | 最近消息为语音 |
| last_msg_type | \`43\` | 最近消息为视频 |
| last_msg_type | \`47\` | 最近消息为动画表情 |
| last_msg_type | \`49\` | 最近消息为链接或卡片容器 |
| last_msg_type | \`50\` | 最近消息为通话 |
| last_msg_type | \`10000\` | 最近消息为系统消息 |
| last_msg_sub_type | 微信内部扩展字段 | 最近消息子类型枚举 |
| last_msg_sender | 用户名文本 | 最近消息发送方 |
| last_sender_display_name | 标准字符串形式的文本内容 | 最近发送方展示名缓存 |
| last_msg_ext_type | 微信内部扩展字段 | 最近消息扩展类型 |
| unread_first_pat_msg_local_id | \`>0\` 常见 | 未读拍一拍首条 local_id |
| unread_first_pat_msg_sort_seq | \`>0\` 常见 | 未读拍一拍首条排序序列 |

#### name2id-values
对应表 \`Name2Id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| user_name | 唯一文本 | 会话用户名到 rowid 的映射 |

#### sessionunreadlisttable1-values
对应表 \`SessionUnreadListTable_1\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username_id | 命中 \`Name2Id.rowid\` | 会话外键 |
| server_id | \`>0\` 常见 | 未读消息服务端 ID |
| create_time | 记录事件发生的 Unix 时间戳数值 | 未读消息时间 用于未读序列排序 |

#### sessionunreadstattable1-values
对应表 \`SessionUnreadStatTable_1\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username_id | 命中 \`Name2Id.rowid\` | 会话外键 |
| unread_stat | 微信内部扩展字段 | 未读统计状态位 |

#### sessiondeletetable-values
对应表 \`SessionDeleteTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 会话标识文本 | 被删除会话键 |
| delete_time | 记录事件发生的 Unix 时间戳数值 | 删除时间 |

#### sessionnocontactinfotable-values
对应表 \`SessionNoContactInfoTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 会话标识文本 | 无联系人资料会话键 |
| session_title | 标准字符串形式的文本内容 | 兜底标题 |
`,wT=`---
id: wechat-db-contact
title: contact.db 字段详解
subtitle: 联系人与群关系字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# contact.db 字段详解

## 数据库作用

存储联系人、群聊成员及公众号的详细资料，包含权限标记、备注属性及底层关系映射。

## 表与字段

### \`contact\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#contact-values) | INTEGER 主键 | 联系人记录主键 |
| [username](#contact-values) | TEXT | 联系人唯一标识 单聊对象 群标识 公众号标识都使用该键 |
| [local_type](#contact-values) | INTEGER 普通索引 | 联系人类型编码 常用于区分好友与非好友 |
| [alias](#contact-values) | TEXT | 微信号或账号别名 |
| [encrypt_username](#contact-values) | TEXT | 微信内部扩展字段 |
| [flag](#contact-values) | INTEGER | 联系人状态位 可承载折叠等状态 |
| [delete_flag](#contact-values) | INTEGER | 删除状态标记 |
| [verify_flag](#contact-values) | INTEGER | 认证状态标记 |
| [remark](#contact-values) | TEXT | 备注名 展示优先级通常高于昵称 |
| [remark_quan_pin](#contact-values) | TEXT | 备注全拼 检索键 |
| [remark_pin_yin_initial](#contact-values) | TEXT | 备注首字母 检索键 |
| [nick_name](#contact-values) | TEXT | 昵称 |
| [pin_yin_initial](#contact-values) | TEXT | 昵称首字母 检索键 |
| [quan_pin](#contact-values) | TEXT | 昵称全拼 检索键 |
| [big_head_url](#contact-values) | TEXT | 大头像地址 |
| [small_head_url](#contact-values) | TEXT | 小头像地址 |
| [head_img_md5](#contact-values) | TEXT | 头像内容 MD5 摘要 |
| [chat_room_notify](#contact-values) | INTEGER | 群通知相关状态位 |
| [is_in_chat_room](#contact-values) | INTEGER | 群关系标记 表示该联系人是否处于群体系 |
| [description](#contact-values) | TEXT | 联系人简介文本 |
| [extra_buffer](#contact-values) | BLOB | 微信内部扩展字段 |
| [chat_room_type](#contact-values) | INTEGER | 微信内部扩展字段 |


### \`stranger\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#stranger-values) | INTEGER 主键 | 陌生人记录主键 |
| [username](#stranger-values) | TEXT | 陌生人唯一标识 |
| [local_type](#stranger-values) | INTEGER 普通索引 | 陌生人类型编码 |
| [alias](#stranger-values) | TEXT | 微信号或账号别名 |
| [encrypt_username](#stranger-values) | TEXT | 微信内部扩展字段 |
| [flag](#stranger-values) | INTEGER | 状态位 |
| [delete_flag](#stranger-values) | INTEGER | 删除状态标记 |
| [verify_flag](#stranger-values) | INTEGER | 认证状态标记 |
| [remark](#stranger-values) | TEXT | 备注名 |
| [remark_quan_pin](#stranger-values) | TEXT | 备注全拼 检索键 |
| [remark_pin_yin_initial](#stranger-values) | TEXT | 备注首字母 检索键 |
| [nick_name](#stranger-values) | TEXT | 昵称 |
| [pin_yin_initial](#stranger-values) | TEXT | 昵称首字母 检索键 |
| [quan_pin](#stranger-values) | TEXT | 昵称全拼 检索键 |
| [big_head_url](#stranger-values) | TEXT | 大头像地址 |
| [small_head_url](#stranger-values) | TEXT | 小头像地址 |
| [head_img_md5](#stranger-values) | TEXT | 头像内容 MD5 摘要 |
| [chat_room_notify](#stranger-values) | INTEGER | 群通知相关状态位 |
| [is_in_chat_room](#stranger-values) | INTEGER | 群关系标记 |
| [description](#stranger-values) | TEXT | 简介文本 |
| [extra_buffer](#stranger-values) | BLOB | 微信内部扩展字段 |
| [chat_room_type](#stranger-values) | INTEGER | 微信内部扩展字段 |


### \`chat_room\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#chatroom-values) | INTEGER 主键 | 群记录主键 |
| [username](#chatroom-values) | TEXT | 群唯一标识 通常为 \`xxx@chatroom\` |
| [owner](#chatroom-values) | TEXT | 群主标识 |
| [ext_buffer](#chatroom-values) | BLOB | 微信内部扩展字段 |


### \`chatroom_member\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [room_id](#chatroommember-values) | INTEGER 唯一索引 普通索引 | 群 rowid 外键 指向 \`name2id.rowid\` |
| [member_id](#chatroommember-values) | INTEGER 唯一索引 普通索引 | 成员 rowid 外键 指向 \`name2id.rowid\` |


### \`name2id\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#name2id-values) | TEXT 主键 唯一索引 | 用户名到 rowid 的基础映射键 群成员关系依赖该映射 |


### \`encrypt_name2id\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#encryptname2id-values) | TEXT 主键 唯一索引 | 加密用户名到 rowid 的映射键 |


### \`contact_label\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [label_id_](#contactlabel-values) | INTEGER 主键 | 标签 ID |
| [label_name_](#contactlabel-values) | TEXT | 标签名称 |
| [sort_order_](#contactlabel-values) | INTEGER | 标签排序权重 |


### \`ticket_info\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#ticketinfo-values) | INTEGER 主键 | 记录主键 |
| [ticket](#ticketinfo-values) | TEXT | 联系人验证票据 |


### \`stranger_ticket_info\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#strangerticketinfo-values) | INTEGER 主键 | 记录主键 |
| [ticket](#strangerticketinfo-values) | TEXT | 陌生人验证票据 |


### \`biz_info\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#bizinfo-values) | INTEGER 主键 | 公众号资料记录主键 |
| [username](#bizinfo-values) | TEXT | 公众号标识 |
| [type](#bizinfo-values) | INTEGER | 账号类型编码 |
| [accept_type](#bizinfo-values) | INTEGER | 接收类型配置 |
| [child_type](#bizinfo-values) | INTEGER | 子类型编码 |
| [version](#bizinfo-values) | INTEGER | 资料版本号 |
| [external_info](#bizinfo-values) | TEXT | 外部资料文本 |
| [brand_info](#bizinfo-values) | TEXT | 品牌资料文本 |
| [brand_icon_url](#bizinfo-values) | TEXT | 品牌图标地址 |
| [brand_list](#bizinfo-values) | TEXT | 品牌列表文本 |
| [brand_flag](#bizinfo-values) | INTEGER | 品牌状态位 |
| [belong](#bizinfo-values) | TEXT | 归属信息 |
| [ext_buffer](#bizinfo-values) | BLOB | 微信内部扩展字段 |
| [home_url](#bizinfo-values) | TEXT | 主页地址 |
| [sync_version](#bizinfo-values) | TEXT | 同步版本标识 |


### \`biz_profile\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#bizprofile-values) | TEXT | 公众号标识 |
| [service_type](#bizprofile-values) | INTEGER | 服务类型编码 |
| [article_count](#bizprofile-values) | INTEGER | 历史文章数量 |
| [friend_sub_count](#bizprofile-values) | INTEGER | 关注人数 |
| [is_subscribe](#bizprofile-values) | INTEGER | 当前账号是否已关注 |
| [offset](#bizprofile-values) | TEXT | 分页游标 |
| [time_stamp](#bizprofile-values) | INTEGER 普通索引 | 更新时间戳 |
| [is_end](#bizprofile-values) | INTEGER | 是否到达列表末尾 |
| [resp_buffer](#bizprofile-values) | BLOB | 微信内部扩展字段 |


### \`biz_session_feeds\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#bizsessionfeeds-values) | TEXT 唯一索引 | 公众号会话标识 |
| [showname](#bizsessionfeeds-values) | TEXT | 展示名称 |
| [desc](#bizsessionfeeds-values) | TEXT | 摘要描述 |
| [type](#bizsessionfeeds-values) | INTEGER | 会话类型编码 |
| [unread_count](#bizsessionfeeds-values) | INTEGER | 未读计数 |
| [update_time](#bizsessionfeeds-values) | INTEGER | 更新时间戳 |
| [create_time](#bizsessionfeeds-values) | INTEGER | 创建时间戳 |
| [biz_attr_version](#bizsessionfeeds-values) | INTEGER | 业务属性版本号 |


### \`openim_acct_type\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [lang_id](#openimaccttype-values) | INTEGER 联合主键 唯一索引 | 语言 ID |
| [acc_type_id](#openimaccttype-values) | TEXT 联合主键 唯一索引 | 账号类型 ID |
| [update_time](#openimaccttype-values) | INTEGER | 更新时间戳 |
| [ext_buffer](#openimaccttype-values) | BLOB | 微信内部扩展字段 |


### \`openim_appid\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [lang_id](#openimappid-values) | INTEGER 联合主键 唯一索引 | 语言 ID |
| [app_id](#openimappid-values) | TEXT 联合主键 唯一索引 | 应用 ID |
| [acct_type_id](#openimappid-values) | TEXT | 账号类型引用 |
| [update_time](#openimappid-values) | INTEGER | 更新时间戳 |
| [ext_buffer](#openimappid-values) | BLOB | 微信内部扩展字段 |


### \`openim_wording\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [lang_id](#openimwording-values) | INTEGER 联合主键 唯一索引 | 语言 ID |
| [app_id](#openimwording-values) | TEXT 联合主键 唯一索引 | 应用 ID |
| [wording_id](#openimwording-values) | TEXT 联合主键 唯一索引 | 文案 ID |
| [wording](#openimwording-values) | TEXT | 文案正文 |
| [pinyin](#openimwording-values) | TEXT | 拼音检索键 |
| [quan_pin](#openimwording-values) | TEXT | 全拼检索键 |
| [update_time](#openimwording-values) | INTEGER | 更新时间戳 |
| [ext_buffer](#openimwording-values) | BLOB | 微信内部扩展字段 |


### \`chat_room_info_detail\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [room_id_](#chatroominfodetail-values) | INTEGER 主键 | 群 rowid |
| [username_](#chatroominfodetail-values) | TEXT | 群标识 |
| [announcement_](#chatroominfodetail-values) | TEXT | 群公告正文 |
| [announcement_editor_](#chatroominfodetail-values) | TEXT | 群公告编辑者 |
| [announcement_publish_time_](#chatroominfodetail-values) | INTEGER | 群公告发布时间 |
| [chat_room_status_](#chatroominfodetail-values) | INTEGER | 群状态位 |
| [room_top_msg_closed_id_list_text_](#chatroominfodetail-values) | TEXT | 微信内部扩展字段 |
| [xml_announcement_](#chatroominfodetail-values) | TEXT | 公告 XML 原文 |
| [ext_buffer_](#chatroominfodetail-values) | BLOB | 微信内部扩展字段 |


### \`oplog\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [id](#oplog-values) | INTEGER 主键 | 操作日志记录主键 |
| [buffer](#oplog-values) | BLOB | 微信内部扩展字段 |

## 字段取值详解

#### contact-values
对应表 \`contact\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 联系人记录主键 |
| username | 以 \`@chatroom\` 结尾 | 群对象标识 |
| username | 以 \`gh_\` 开头 | 公众号对象标识 |
| username | 其他常规值 | 个人联系人或系统账号 |
| local_type | \`1\` | 好友关系 |
| local_type | \`0\` 且 \`quan_pin\` 非空 | 曾经好友或已变更关系联系人 |
| alias | 标准字符串形式的文本内容 | 微信号或账号别名 |
| encrypt_username | 微信内部扩展字段 | 微信内部预留的扩展字段 |
| flag | \`flag & 0x10000000 != 0\` | 折叠状态为真 |
| flag | 其他位组合 | 其他状态位 暂未完整公开 |
| delete_flag | 微信内部扩展字段 | 删除状态枚举 暂未完整公开 |
| verify_flag | 微信内部扩展字段 | 认证状态枚举 暂未完整公开 |
| remark | 非空优先 | 展示名优先级最高 |
| remark_quan_pin | 拼音文本 | 备注全拼检索 |
| remark_pin_yin_initial | 首字母文本 | 备注首字母检索 |
| nick_name | 非空回退 | remark 为空时作为展示名 |
| pin_yin_initial | 首字母文本 | 昵称首字母检索 |
| quan_pin | 拼音文本 | 昵称全拼检索 |
| big_head_url | 非空优先 | 头像地址优先级高于 \`small_head_url\` |
| small_head_url | big 为空时使用 | 头像地址回退值 |
| head_img_md5 | 底层通过计算得出的 32 位消息摘要，作为文件内容的唯一数字指纹 | 头像内容指纹 |
| chat_room_notify | 微信内部扩展字段 | 群通知相关状态位 |
| is_in_chat_room | \`1\` 或 \`0\` | 是否处于群体系关系 |
| description | 标准字符串形式的文本内容 | 联系人简介 |
| extra_buffer | protobuf field \`12\` 非 \`0\` | 免打扰状态为真 |
| extra_buffer | 其他字段 | 微信内部扩展语义，目前尚未完整公开 |
| chat_room_type | 微信内部扩展字段 | 群类型枚举 暂未完整公开 |

#### stranger-values
对应表 \`stranger\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 陌生人记录主键 |
| username | 账号标识文本 | 陌生人唯一键 |
| local_type | 微信内部扩展字段 | 陌生人关系类型枚举 |
| alias | 标准字符串形式的文本内容 | 陌生人别名 |
| encrypt_username | 微信内部扩展字段 | 微信内部预留的扩展字段 |
| flag | 微信内部扩展字段 | 状态位组合 |
| delete_flag | 微信内部扩展字段 | 删除状态枚举 |
| verify_flag | 微信内部扩展字段 | 认证状态枚举 |
| remark | 标准字符串形式的文本内容 | 备注名 |
| remark_quan_pin | 拼音文本 | 备注全拼检索 |
| remark_pin_yin_initial | 首字母文本 | 备注首字母检索 |
| nick_name | 标准字符串形式的文本内容 | 昵称 |
| pin_yin_initial | 首字母文本 | 昵称首字母检索 |
| quan_pin | 拼音文本 | 昵称全拼检索 |
| big_head_url | 非空优先 | 头像优先地址 |
| small_head_url | big 为空时使用 | 头像回退地址 |
| head_img_md5 | 底层通过计算得出的 32 位消息摘要，作为文件内容的唯一数字指纹 | 头像内容指纹 |
| chat_room_notify | 微信内部扩展字段 | 群通知相关状态位 |
| is_in_chat_room | \`1\` 或 \`0\` | 是否参与群关系 |
| description | 标准字符串形式的文本内容 | 简介文本 |
| extra_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |
| chat_room_type | 微信内部扩展字段 | 群类型枚举 |

#### chatroom-values
对应表 \`chat_room\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 群记录主键 |
| username | 以 \`@chatroom\` 结尾 | 群唯一标识 |
| owner | 用户名文本 | 群主标识 |
| ext_buffer | 微信内部扩展字段 | 群扩展信息载荷 |

#### chatroommember-values
对应表 \`chatroom_member\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| room_id | 命中 \`name2id.rowid\` | 群对象外键 |
| member_id | 命中 \`name2id.rowid\` | 成员对象外键 |

#### name2id-values
对应表 \`name2id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 唯一文本 | 用户名到 rowid 的基础映射 |

#### encryptname2id-values
对应表 \`encrypt_name2id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 唯一文本 | 加密用户名到 rowid 的映射 |

#### contactlabel-values
对应表 \`contact_label\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| label_id_ | 正整数 | 标签主键 |
| label_name_ | 标准字符串形式的文本内容 | 标签名称 |
| sort_order_ | 数值越小通常越靠前 | 标签排序权重 |

#### ticketinfo-values
对应表 \`ticket_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 票据记录主键 |
| ticket | 票据字符串 | 联系人验证票据 |

#### strangerticketinfo-values
对应表 \`stranger_ticket_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 票据记录主键 |
| ticket | 票据字符串 | 陌生人验证票据 |

#### bizinfo-values
对应表 \`biz_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 公众号资料主键 |
| username | 以 \`gh_\` 开头常见 | 公众号标识 |
| type | 微信内部扩展字段 | 公众号账号类型枚举 |
| accept_type | 微信内部扩展字段 | 接收类型配置枚举 |
| child_type | 微信内部扩展字段 | 子类型枚举 |
| version | 递增版本号 | 资料版本控制 |
| external_info | 标准字符串形式的文本内容 | 外部资料 |
| brand_info | 标准字符串形式的文本内容 | 品牌资料 |
| brand_icon_url | 标准格式的网络地址（URL） | 品牌图标地址 |
| brand_list | 标准字符串形式的文本内容 | 品牌列表信息 |
| brand_flag | 微信内部扩展字段 | 品牌状态位 |
| belong | 标准字符串形式的文本内容 | 归属信息 |
| ext_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |
| home_url | 标准格式的网络地址（URL） | 主页地址 |
| sync_version | 文本版本号 | 同步版本标识 |

#### bizprofile-values
对应表 \`biz_profile\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 公众号标识 | 资料归属账号 |
| service_type | 微信内部扩展字段 | 公众号服务类型 |
| article_count | \`>=0\` | 历史文章数量 |
| friend_sub_count | \`>=0\` | 关注人数 |
| is_subscribe | \`1\` | 当前账号已关注 |
| is_subscribe | \`0\` | 当前账号未关注 |
| offset | 分页游标字符串 | 拉取下一批资料的游标 |
| time_stamp | 记录事件发生的 Unix 时间戳数值 | 资料更新时间 |
| is_end | \`1\` | 已到列表末尾 |
| is_end | \`0\` | 仍有后续分页 |
| resp_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |

#### bizsessionfeeds-values
对应表 \`biz_session_feeds\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 公众号标识 | 会话归属账号 |
| showname | 标准字符串形式的文本内容 | 展示名称 |
| desc | 标准字符串形式的文本内容 | 摘要描述 |
| type | 微信内部扩展字段 | 会话类型枚举 |
| unread_count | \`0\` | 当前无未读 |
| unread_count | \`>0\` | 当前有未读 |
| update_time | 记录事件发生的 Unix 时间戳数值 | 最近更新时间 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 记录创建时间 |
| biz_attr_version | 递增版本号 | 业务属性版本控制 |

#### openimaccttype-values
对应表 \`openim_acct_type\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| lang_id | 语言编号 | 语言维度主键 |
| acc_type_id | 类型字符串 | 账号类型主键 |
| update_time | 记录事件发生的 Unix 时间戳数值 | 更新时间 |
| ext_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |

#### openimappid-values
对应表 \`openim_appid\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| lang_id | 语言编号 | 语言维度主键 |
| app_id | 应用标识 | 应用主键 |
| acct_type_id | 类型字符串 | 关联账号类型 |
| update_time | 记录事件发生的 Unix 时间戳数值 | 更新时间 |
| ext_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |

#### openimwording-values
对应表 \`openim_wording\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| lang_id | 语言编号 | 语言维度主键 |
| app_id | 应用标识 | 应用维度主键 |
| wording_id | 文案标识 | 文案主键 |
| wording | 标准字符串形式的文本内容 | 文案正文 |
| pinyin | 拼音文本 | 拼音检索 |
| quan_pin | 全拼文本 | 全拼检索 |
| update_time | 记录事件发生的 Unix 时间戳数值 | 更新时间 |
| ext_buffer | 微信内部扩展字段 | 微信内部预留的扩展字段 |

#### chatroominfodetail-values
对应表 \`chat_room_info_detail\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| room_id_ | 命中群 rowid | 群对象主键 |
| username_ | 以 \`@chatroom\` 结尾 | 群标识 |
| announcement_ | 标准字符串形式的文本内容 | 群公告正文 |
| announcement_editor_ | 用户名文本 | 公告编辑者 |
| announcement_publish_time_ | 记录事件发生的 Unix 时间戳数值 | 公告发布时间 |
| chat_room_status_ | 微信内部扩展字段 | 群状态位 |
| room_top_msg_closed_id_list_text_ | 微信内部扩展字段 | 微信内部预留的扩展字段 |
| xml_announcement_ | XML 文本 | 公告原文 |
| ext_buffer_ | 微信内部扩展字段 | 微信内部预留的扩展字段 |

#### oplog-values
对应表 \`oplog\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数主键 | 操作日志主键 |
| buffer | 微信内部扩展字段 | 操作日志二进制载荷 |
`,CT=`---
id: wechat-db-sns
title: sns.db 字段详解
subtitle: 朋友圈字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# sns.db 字段详解

## 数据库作用

维护朋友圈时间线的 XML 结构化内容、评论互动数据及本地缓存状态。

## 表与字段

### \`SnsTimeLine\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snstimeline-values) | INTEGER 主键 唯一索引 | 朋友圈主键 雪花型时间键 可直接用于时间排序 |
| [user_name](#snstimeline-values) | TEXT | 动态发布者标识 |
| [content](#snstimeline-values) | TEXT | 朋友圈 XML 正文 包含文本 媒体 点赞 评论等主体信息 |
| [pack_info_buf](#snstimeline-values) | TEXT | 微信内部扩展字段 |


### \`SnsAdTimeLine\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snsadtimeline-values) | INTEGER 主键 唯一索引 | 广告动态主键 |
| [username](#snsadtimeline-values) | TEXT | 发布者标识 |
| [content](#snsadtimeline-values) | TEXT | 广告动态 XML 正文 |
| [create_time](#snsadtimeline-values) | INTEGER 普通索引 | 动态创建时间 |
| [ad_content](#snsadtimeline-values) | TEXT | 广告内容文本 |
| [ad_create_time](#snsadtimeline-values) | INTEGER | 广告创建时间 |
| [exposure_time](#snsadtimeline-values) | INTEGER | 广告曝光时间 |
| [exposure_count](#snsadtimeline-values) | INTEGER | 广告曝光次数 |
| [remind_source_info](#snsadtimeline-values) | TEXT | 广告提醒来源信息 |
| [remind_self_info](#snsadtimeline-values) | TEXT | 与当前账号相关的提醒信息 |
| [extra_data](#snsadtimeline-values) | TEXT | 扩展广告数据 |


### \`SnsMessage_tmp3\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#snsmessagetmp3-values) | INTEGER 主键 普通索引 | 互动消息本地主键 |
| [create_time](#snsmessagetmp3-values) | INTEGER 普通索引 | 互动消息创建时间 |
| [type](#snsmessagetmp3-values) | INTEGER | 互动类型编码 如点赞 评论 提醒 |
| [feed_id](#snsmessagetmp3-values) | INTEGER | 关联动态 ID |
| [is_unread](#snsmessagetmp3-values) | INTEGER | 未读标记 |
| [from_username](#snsmessagetmp3-values) | TEXT | 发起方标识 |
| [from_nickname](#snsmessagetmp3-values) | TEXT | 发起方昵称 |
| [to_username](#snsmessagetmp3-values) | TEXT | 目标方标识 |
| [to_nickname](#snsmessagetmp3-values) | TEXT | 目标方昵称 |
| [content](#snsmessagetmp3-values) | TEXT | 互动 XML 内容 |
| [serialized_comment](#snsmessagetmp3-values) | TEXT | 评论序列化文本 |
| [serialized_ref](#snsmessagetmp3-values) | TEXT | 引用序列化文本 |
| [comment_id](#snsmessagetmp3-values) | INTEGER | 评论 ID |
| [client_id](#snsmessagetmp3-values) | TEXT | 客户端任务 ID |
| [comment64_id](#snsmessagetmp3-values) | INTEGER | 64 位评论 ID |
| [comment_flag](#snsmessagetmp3-values) | INTEGER | 评论状态位 |
| [serialized_comment_buf](#snsmessagetmp3-values) | BLOB | 微信内部扩展字段 |
| [serialized_ref_buf](#snsmessagetmp3-values) | BLOB | 微信内部扩展字段 |
| [del_status](#snsmessagetmp3-values) | INTEGER | 删除状态 |
| [is_relative_me](#snsmessagetmp3-values) | INTEGER | 是否与当前账号相关 |


### \`SnsDraft\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#snsdraft-values) | INTEGER 主键 | 草稿主键 |
| [create_time](#snsdraft-values) | INTEGER | 草稿创建时间 |
| [ui_type](#snsdraft-values) | INTEGER 唯一索引 | 草稿对应发布界面类型 |
| [content](#snsdraft-values) | TEXT | 草稿 XML 内容 |
| [client_id](#snsdraft-values) | TEXT | 客户端任务 ID |
| [status](#snsdraft-values) | INTEGER | 草稿状态 |


### \`SnsPublishTask\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#snspublishtask-values) | INTEGER 主键 | 发布任务主键 |
| [create_time](#snspublishtask-values) | INTEGER | 任务创建时间 |
| [ui_type](#snspublishtask-values) | INTEGER 唯一索引 | 发布界面类型 |
| [content](#snspublishtask-values) | TEXT | 发布任务 XML 内容 |
| [client_id](#snspublishtask-values) | TEXT | 客户端任务 ID |
| [status](#snspublishtask-values) | INTEGER | 发布状态 |


### \`SnsPendingDraftDeletionTable\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#snspendingdraftdeletiontable-values) | INTEGER 主键 | 待删草稿主键 |
| [create_time](#snspendingdraftdeletiontable-values) | INTEGER | 创建时间 |
| [ui_type](#snspendingdraftdeletiontable-values) | INTEGER | 发布界面类型 |
| [content](#snspendingdraftdeletiontable-values) | TEXT | 待删草稿 XML 内容 |
| [client_id](#snspendingdraftdeletiontable-values) | TEXT | 客户端任务 ID |
| [status](#snspendingdraftdeletiontable-values) | INTEGER | 任务状态 |
| [tid](#snspendingdraftdeletiontable-values) | TEXT | 关联朋友圈主键 |


### \`SnsTopItem_1\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snstopitem1-values) | INTEGER | 置顶项关联动态主键 |
| [username](#snstopitem1-values) | TEXT | 置顶项所属用户 |
| [summary](#snstopitem1-values) | TEXT | 微信内部扩展字段 |
| [create_time](#snstopitem1-values) | INTEGER | 置顶项创建时间 |
| [last_read_time](#snstopitem1-values) | INTEGER | 最近阅读时间 |
| [is_read](#snstopitem1-values) | INTEGER | 已读标记 |


### \`SnsMainTimeLineBreakFlag\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snsmaintimelinebreakflag-values) | INTEGER | 朋友圈主键 |
| [tid_heigh_bit](#snsmaintimelinebreakflag-values) | INTEGER 联合主键 唯一索引 | tid 高位分段键 |
| [tid_low_bit](#snsmaintimelinebreakflag-values) | INTEGER 联合主键 唯一索引 | tid 低位分段键 |
| [break_flag](#snsmaintimelinebreakflag-values) | INTEGER | 主时间线分页断点标记 |


### \`SnsUserTimeLineBreakFlagV2\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snsusertimelinebreakflagv2-values) | INTEGER | 朋友圈主键 |
| [tid_heigh_bit](#snsusertimelinebreakflagv2-values) | INTEGER 普通索引 | tid 高位分段键 |
| [tid_low_bit](#snsusertimelinebreakflagv2-values) | INTEGER 普通索引 | tid 低位分段键 |
| [break_flag](#snsusertimelinebreakflagv2-values) | INTEGER | 用户时间线分页断点标记 |
| [user_name](#snsusertimelinebreakflagv2-values) | TEXT 普通索引 | 用户标识 |


### \`SnsErrorMessage\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [local_id](#snserrormessage-values) | INTEGER 主键 | 错误记录主键 |
| [error_type](#snserrormessage-values) | INTEGER 普通索引 | 错误类型编码 |
| [creat_time](#snserrormessage-values) | INTEGER 普通索引 | 错误发生时间 |
| [tid](#snserrormessage-values) | INTEGER 普通索引 | 关联朋友圈主键 |
| [packed_info_data](#snserrormessage-values) | TEXT | 微信内部扩展字段 |


### \`SnsIgnoredDataItem\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snsignoreddataitem-values) | INTEGER 主键 | 被忽略的动态主键 |


### \`SnsNoteVoice\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [tid](#snsnotevoice-values) | INTEGER 联合主键 唯一索引 | 动态主键 |
| [data_id](#snsnotevoice-values) | TEXT 联合主键 唯一索引 | 语音条目 ID |
| [buff](#snsnotevoice-values) | TEXT | 语音数据内容 |

## 字段取值详解

#### snstimeline-values
对应表 \`SnsTimeLine\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | \`createTime = (tid >> 23) / 1000\` | 可由主键反推出发布时间 |
| tid | 高 41 位时间 低 23 位序列 | 雪花型主键结构 |
| user_name | 用户名文本 | 动态发布者 |
| content | XML 中 \`ContentObject.type = 1\` | 图片动态 |
| content | XML 中 \`ContentObject.type = 15\` | 视频动态 |
| content | XML 中其他 type | 微信内部扩展字段 |
| pack_info_buf | 微信内部扩展字段 | 微信内部扩展字段 |

#### snsadtimeline-values
对应表 \`SnsAdTimeLine\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 雪花型主键 | 广告动态主键 |
| username | 用户名文本 | 广告发布方 |
| content | 广告 XML 文本 | 广告主体内容 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 动态创建时间 |
| ad_content | 标准字符串形式的文本内容 | 广告内容 |
| ad_create_time | 记录事件发生的 Unix 时间戳数值 | 广告创建时间 |
| exposure_time | 记录事件发生的 Unix 时间戳数值 | 广告曝光时间 |
| exposure_count | \`>=0\` | 曝光次数 |
| remind_source_info | 标准字符串形式的文本内容 | 来源提醒信息 |
| remind_self_info | 标准字符串形式的文本内容 | 与当前账号相关提醒 |
| extra_data | 微信内部扩展字段 | 扩展载荷 |

#### snsmessagetmp3-values
对应表 \`SnsMessage_tmp3\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 互动消息主键 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 互动时间 |
| type | 微信内部扩展字段 | 互动类型枚举 |
| feed_id | 朋友圈 ID | 关联动态 |
| is_unread | \`1\` | 互动未读 |
| is_unread | \`0\` | 互动已读 |
| from_username | 用户名文本 | 发起方 |
| from_nickname | 标准字符串形式的文本内容 | 发起方昵称 |
| to_username | 用户名文本 | 目标方 |
| to_nickname | 标准字符串形式的文本内容 | 目标方昵称 |
| content | XML 文本 | 互动主体 |
| serialized_comment | 标准字符串形式的文本内容 | 评论序列化内容 |
| serialized_ref | 标准字符串形式的文本内容 | 引用序列化内容 |
| comment_id | 数值 ID | 评论标识 |
| client_id | 客户端任务 ID | 客户端追踪键 |
| comment64_id | 64 位数值 ID | 评论长整型标识 |
| comment_flag | 微信内部扩展字段 | 评论状态位 |
| serialized_comment_buf | 微信内部扩展字段 | 微信内部扩展字段 |
| serialized_ref_buf | 微信内部扩展字段 | 微信内部扩展字段 |
| del_status | 微信内部扩展字段 | 删除状态枚举 |
| is_relative_me | \`1\` | 与当前账号相关 |
| is_relative_me | \`0\` | 与当前账号无直接关系 |

#### snsdraft-values
对应表 \`SnsDraft\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 草稿主键 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 草稿创建时间 |
| ui_type | 微信内部扩展字段 | 发布界面类型 |
| content | XML 文本 | 草稿内容 |
| client_id | 客户端任务 ID | 客户端追踪键 |
| status | 微信内部扩展字段 | 草稿状态枚举 |

#### snspublishtask-values
对应表 \`SnsPublishTask\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 发布任务主键 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 任务创建时间 |
| ui_type | 微信内部扩展字段 | 发布界面类型 |
| content | XML 文本 | 发布任务内容 |
| client_id | 客户端任务 ID | 客户端追踪键 |
| status | 微信内部扩展字段 | 发布状态枚举 |

#### snspendingdraftdeletiontable-values
对应表 \`SnsPendingDraftDeletionTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 待删任务主键 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 创建时间 |
| ui_type | 微信内部扩展字段 | 发布界面类型 |
| content | XML 文本 | 待删草稿内容 |
| client_id | 客户端任务 ID | 客户端追踪键 |
| status | 微信内部扩展字段 | 任务状态枚举 |
| tid | 朋友圈 ID 文本 | 关联动态主键 |

#### snstopitem1-values
对应表 \`SnsTopItem_1\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 朋友圈 ID | 置顶动态键 |
| username | 用户名文本 | 置顶项所属用户 |
| summary | 微信内部扩展字段 | 置顶摘要 |
| create_time | 记录事件发生的 Unix 时间戳数值 | 置顶创建时间 |
| last_read_time | 记录事件发生的 Unix 时间戳数值 | 最近阅读时间 |
| is_read | \`1\` | 已读 |
| is_read | \`0\` | 未读 |

#### snsmaintimelinebreakflag-values
对应表 \`SnsMainTimeLineBreakFlag\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 朋友圈 ID | 对应动态主键 |
| tid_heigh_bit | tid 高位切片 | 时间线分段键 |
| tid_low_bit | tid 低位切片 | 时间线分段键 |
| break_flag | 微信内部扩展字段 | 主时间线分页断点位 |

#### snsusertimelinebreakflagv2-values
对应表 \`SnsUserTimeLineBreakFlagV2\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 朋友圈 ID | 对应动态主键 |
| tid_heigh_bit | tid 高位切片 | 用户时间线分段键 |
| tid_low_bit | tid 低位切片 | 用户时间线分段键 |
| break_flag | 微信内部扩展字段 | 用户时间线分页断点位 |
| user_name | 用户名文本 | 分页断点归属用户 |

#### snserrormessage-values
对应表 \`SnsErrorMessage\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| local_id | 系统自动生成的递增式正整数主键 | 错误记录主键 |
| error_type | 微信内部扩展字段 | 错误类型枚举 |
| creat_time | 记录事件发生的 Unix 时间戳数值 | 错误发生时间 |
| tid | 朋友圈 ID | 关联动态 |
| packed_info_data | 微信内部扩展字段 | 微信内部扩展字段 |

#### snsignoreddataitem-values
对应表 \`SnsIgnoredDataItem\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 朋友圈 ID | 被忽略动态主键 |

#### snsnotevoice-values
对应表 \`SnsNoteVoice\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| tid | 朋友圈 ID | 语音归属动态 |
| data_id | 语音条目 ID | 动态内语音资源标识 |
| buff | 文本或编码数据 | 语音内容载荷 |
`,NT=`---
id: wechat-db-message-fts
title: message_fts.db 字段详解
subtitle: 全文检索字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# message_fts.db 字段详解

## 数据库作用

基于 SQLite FTS 引擎实现的全文检索索引库，用于加速聊天记录的关键词搜索

## 表组与字段

### \`table_info\`

包含表

- \`table_info\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| Key | TEXT 主键 唯一索引 | 索引配置键 | 配置键名 => 索引配置主键 |
| ValueInt64 | INTEGER | 索引整型配置值 | 由系统定义并使用的整型配置项 => 整型配置承载位 |
| ValueDouble | REAL | 索引浮点配置值 | 由系统定义并使用的浮点类配置项 => 浮点配置承载位 |
| ValueStdStr | TEXT | 索引字符串配置值 | 系统使用的标准模式字符串 => 字符串配置承载位 |
| ValueBlob | BLOB | 微信内部预留或扩展字段 | 微信内部预留或扩展字段 => 二进制配置承载位 |
| db_time_stamp | INTEGER | 索引批次时间戳 | 记录事件发生的 Unix 时间戳数值 => 索引批次时间 |
| start_local_id | INTEGER | 批次起始 local_id | \`>=0\` => 批次起始消息 |
| end_local_id | INTEGER | 批次结束 local_id | \`>= start_local_id\` => 批次结束消息 |
| session_id | INTEGER | 会话 rowid | 命中 \`name2id.rowid\` => 会话映射键 |


### \`ImgTableInfo\`

包含表

- \`ImgTableInfo\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| Key | TEXT 主键 唯一索引 | 图像索引配置键 | 配置键名 => 图像索引配置主键 |
| ValueInt64 | INTEGER | 图像索引整型配置值 | 由系统定义并使用的整型配置项 => 整型配置承载位 |
| ValueDouble | REAL | 图像索引浮点配置值 | 由系统定义并使用的浮点类配置项 => 浮点配置承载位 |
| ValueStdStr | TEXT | 图像索引字符串配置值 | 系统使用的标准模式字符串 => 字符串配置承载位 |
| ValueBlob | BLOB | 微信内部预留或扩展字段 | 微信内部预留或扩展字段 => 二进制配置承载位 |


### \`ImgFtsAux*\`

包含表

- \`ImgFtsAux0V0\`
- \`ImgFtsAux1V0\`
- \`ImgFtsAux2V0\`
- \`ImgFtsAux3V0\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| acontent | TEXT | 图像相关检索正文 | 可检索文本 => 图像相关检索正文 |
| message_local_id | INTEGER 联合主键 唯一索引 | 消息 local_id | 消息 local_id => 反查原消息主键 |
| sort_seq | INTEGER 联合主键 唯一索引 | 全局排序序列 | 毫秒序列 => 检索排序主键 |
| local_type | INTEGER | 消息类型编码 | 消息类型编码 => 命中消息类型 |
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 会话映射键 |
| sender_id | INTEGER | 发送者 rowid | 发送者 rowid => 发送方映射键 |
| create_time | INTEGER | 消息创建时间 | 记录事件发生的 Unix 时间戳数值（秒级） => 消息时间 |


### \`message_fts_v3_aux_*\`

包含表

- \`message_fts_v3_aux_0\`
- \`message_fts_v3_aux_1\`
- \`message_fts_v3_aux_2\`
- \`message_fts_v3_aux_3\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| message_local_id | INTEGER 联合主键 唯一索引 | 消息 local_id | 消息 local_id => 反查消息主键 |
| sort_seq | INTEGER 联合主键 唯一索引 | 全局排序序列 | 毫秒序列 => 检索排序主键 |
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 会话映射键 |


### \`message_fts_v4_aux_*\`

包含表

- \`message_fts_v4_aux_0\`
- \`message_fts_v4_aux_1\`
- \`message_fts_v4_aux_2\`
- \`message_fts_v4_aux_3\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| message_local_id | INTEGER 联合主键 唯一索引 | 消息 local_id | 消息 local_id => 反查消息主键 |
| sort_seq | INTEGER 联合主键 唯一索引 | 全局排序序列 | 毫秒序列 => 检索排序主键 |
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 会话映射键 |


### \`ImgRangeV0 / message_fts_v3_range / message_fts_v4_range\`

包含表

- \`ImgRangeV0\`
- \`message_fts_v3_range\`
- \`message_fts_v4_range\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| db_time_stamp | INTEGER 联合主键 唯一索引 | 索引批次时间戳 | 记录事件发生的 Unix 时间戳数值 => 索引批次时间 |
| start_local_id | INTEGER | 批次起始 local_id | \`>=0\` => 批次起始消息 |
| end_local_id | INTEGER | 批次结束 local_id | \`>= start_local_id\` => 批次结束消息 |
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 批次归属会话 |


### \`deleteImgFtsV0 / message_fts_v3_session_delete_info / message_fts_v4_session_delete_info\`

包含表

- \`deleteImgFtsV0\`
- \`message_fts_v3_session_delete_info\`
- \`message_fts_v4_session_delete_info\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 删除区间归属会话 |
| start_local_id | INTEGER | 删除区间起始 local_id | \`>=0\` => 删除区间起点 |
| end_local_id | INTEGER | 删除区间结束 local_id | \`>= start_local_id\` => 删除区间终点 |
| db_time_stamp | INTEGER 联合主键 唯一索引 | 删除批次时间戳 | 记录事件发生的 Unix 时间戳数值 => 删除批次时间 |


### \`ImgFtsV0\`

包含表

- \`ImgFtsV0\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| session_id | INTEGER 联合主键 唯一索引 | 会话 rowid | 会话 rowid => 会话映射键 |
| local_id | INTEGER 联合主键 唯一索引 | 消息 local_id | 消息 local_id => 反查消息主键 |
| create_time | INTEGER | 消息创建时间 | 记录事件发生的 Unix 时间戳数值（秒级） => 消息时间 |
| sort_seq | INTEGER 联合主键 唯一索引 | 全局排序序列 | 毫秒序列 => 检索排序主键 |


### \`message_fts_v3_*_content\`

包含表

- \`message_fts_v3_0_content\`
- \`message_fts_v3_1_content\`
- \`message_fts_v3_2_content\`
- \`message_fts_v3_3_content\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| id | INTEGER 主键 | 内容行主键 与 aux 行号对应 | 系统自动生成的递增式正整数 rowid 主键 => 与 aux 行号对应的内容主键 |
| c0 | ANY | 主检索列 | 主文本列 => 主检索内容 |
| c1 | ANY | 扩展检索列 1 | 扩展列 => 扩展检索内容 |
| c2 | ANY | 扩展检索列 2 | 扩展列 => 扩展检索内容 |
| c3 | ANY | 扩展检索列 3 | 扩展列 => 扩展检索内容 |
| c4 | ANY | 扩展检索列 4 | 扩展列 => 扩展检索内容 |
| c5 | ANY | 扩展检索列 5 | 扩展列 => 扩展检索内容 |


### \`message_fts_v4_*_content\`

包含表

- \`message_fts_v4_0_content\`
- \`message_fts_v4_1_content\`
- \`message_fts_v4_2_content\`
- \`message_fts_v4_3_content\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| id | INTEGER 主键 | 内容行主键 与 aux 行号对应 | 系统自动生成的递增式正整数 rowid 主键 => 与 aux 行号对应的内容主键 |
| c0 | ANY | 主检索列 | 主文本列 => 主检索内容 |
| c1 | ANY | 扩展检索列 1 | 扩展列 => 扩展检索内容 |
| c2 | ANY | 扩展检索列 2 | 扩展列 => 扩展检索内容 |
| c3 | ANY | 扩展检索列 3 | 扩展列 => 扩展检索内容 |
| c4 | ANY | 扩展检索列 4 | 扩展列 => 扩展检索内容 |
| c5 | ANY | 扩展检索列 5 | 扩展列 => 扩展检索内容 |
| c6 | ANY | 扩展检索列 6 | 扩展列 => 扩展检索内容 |


### \`FTS *_data\`

包含表

- \`ImgFts0V0_data\`
- \`ImgFts1V0_data\`
- \`ImgFts2V0_data\`
- \`ImgFts3V0_data\`
- \`message_fts_v3_0_data\`
- \`message_fts_v3_1_data\`
- \`message_fts_v3_2_data\`
- \`message_fts_v3_3_data\`
- \`message_fts_v4_0_data\`
- \`message_fts_v4_1_data\`
- \`message_fts_v4_2_data\`
- \`message_fts_v4_3_data\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| id | INTEGER 主键 | 倒排块主键 | 段块 ID => 倒排块主键 |
| block | BLOB | FTS 倒排块二进制数据 | 二进制块 => FTS 倒排索引数据 |


### \`FTS *_docsize\`

包含表

- \`ImgFts0V0_docsize\`
- \`ImgFts1V0_docsize\`
- \`ImgFts2V0_docsize\`
- \`ImgFts3V0_docsize\`
- \`message_fts_v3_0_docsize\`
- \`message_fts_v3_1_docsize\`
- \`message_fts_v3_2_docsize\`
- \`message_fts_v3_3_docsize\`
- \`message_fts_v4_0_docsize\`
- \`message_fts_v4_1_docsize\`
- \`message_fts_v4_2_docsize\`
- \`message_fts_v4_3_docsize\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| id | INTEGER 主键 | 文档长度记录主键 | 文档 ID => 文档长度记录主键 |
| sz | BLOB | FTS 文档长度编码 | 编码二进制 => 文档长度统计数据 |


### \`FTS *_config\`

包含表

- \`ImgFts0V0_config\`
- \`ImgFts1V0_config\`
- \`ImgFts2V0_config\`
- \`ImgFts3V0_config\`
- \`message_fts_v3_0_config\`
- \`message_fts_v3_1_config\`
- \`message_fts_v3_2_config\`
- \`message_fts_v3_3_config\`
- \`message_fts_v4_0_config\`
- \`message_fts_v4_1_config\`
- \`message_fts_v4_2_config\`
- \`message_fts_v4_3_config\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| k | ANY 主键 非空 唯一索引 | FTS 配置键 | 配置键 => FTS 配置主键 |
| v | ANY | FTS 配置值 | 配置值 => FTS 配置内容 |


### \`FTS *_idx\`

包含表

- \`ImgFts0V0_idx\`
- \`ImgFts1V0_idx\`
- \`ImgFts2V0_idx\`
- \`ImgFts3V0_idx\`
- \`message_fts_v3_0_idx\`
- \`message_fts_v3_1_idx\`
- \`message_fts_v3_2_idx\`
- \`message_fts_v3_3_idx\`
- \`message_fts_v4_0_idx\`
- \`message_fts_v4_1_idx\`
- \`message_fts_v4_2_idx\`
- \`message_fts_v4_3_idx\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| segid | ANY 联合主键 非空 唯一索引 | 倒排段 ID | 段 ID => 倒排段编号 |
| term | ANY 联合主键 非空 唯一索引 | 分词词项 | 分词词项 => 倒排词条键 |
| pgno | ANY | 倒排页号 | 页号 => 倒排页定位 |


### \`name2id\`

包含表

- \`name2id\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| username | TEXT 主键 唯一索引 | 会话用户名到 rowid 的映射键 检索结果需要靠它还原会话标识 | 唯一文本 => 会话用户名映射键 |


### \`FTS 虚拟主表\`

包含表

- \`ImgFts0V0\` \`ImgFts1V0\` \`ImgFts2V0\` \`ImgFts3V0\`
- \`message_fts_v3_0\` \`message_fts_v3_1\` \`message_fts_v3_2\` \`message_fts_v3_3\`
- \`message_fts_v4_0\` \`message_fts_v4_1\` \`message_fts_v4_2\` \`message_fts_v4_3\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| 虚拟列集合 | FTS 虚表结构 | 全文检索入口与分词索引容器 | 由 FTS 模块定义 => 全文检索入口 |

## 字段取值详解

#### tableinfo-values
对应表组 \`table_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| Key | 配置键名 | 索引配置主键 |
| ValueInt64 | 由系统定义并使用的整型配置项 | 整型配置承载位 |
| ValueDouble | 由系统定义并使用的浮点类配置项 | 浮点配置承载位 |
| ValueStdStr | 系统使用的标准模式字符串 | 字符串配置承载位 |
| ValueBlob | 微信内部预留或扩展字段 | 二进制配置承载位 |
| db_time_stamp | 记录事件发生的 Unix 时间戳数值 | 索引批次时间 |
| start_local_id | \`>=0\` | 批次起始消息 |
| end_local_id | \`>= start_local_id\` | 批次结束消息 |
| session_id | 命中 \`name2id.rowid\` | 会话映射键 |

#### imgtableinfo-values
对应表组 \`ImgTableInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| Key | 配置键名 | 图像索引配置主键 |
| ValueInt64 | 由系统定义并使用的整型配置项 | 整型配置承载位 |
| ValueDouble | 由系统定义并使用的浮点类配置项 | 浮点配置承载位 |
| ValueStdStr | 系统使用的标准模式字符串 | 字符串配置承载位 |
| ValueBlob | 微信内部预留或扩展字段 | 二进制配置承载位 |

#### imgftsaux-values
对应表组 \`ImgFtsAux*\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| acontent | 可检索文本 | 图像相关检索正文 |
| message_local_id | 消息 local_id | 反查原消息主键 |
| sort_seq | 毫秒序列 | 检索排序主键 |
| local_type | 消息类型编码 | 命中消息类型 |
| session_id | 会话 rowid | 会话映射键 |
| sender_id | 发送者 rowid | 发送方映射键 |
| create_time | 记录事件发生的 Unix 时间戳数值（秒级） | 消息时间 |

#### messageftsv3aux-values
对应表组 \`message_fts_v3_aux_*\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| message_local_id | 消息 local_id | 反查消息主键 |
| sort_seq | 毫秒序列 | 检索排序主键 |
| session_id | 会话 rowid | 会话映射键 |

#### messageftsv4aux-values
对应表组 \`message_fts_v4_aux_*\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| message_local_id | 消息 local_id | 反查消息主键 |
| sort_seq | 毫秒序列 | 检索排序主键 |
| session_id | 会话 rowid | 会话映射键 |

#### imgrangev0-messageftsv3range-messageftsv4range-values
对应表组 \`ImgRangeV0 / message_fts_v3_range / message_fts_v4_range\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| db_time_stamp | 记录事件发生的 Unix 时间戳数值 | 索引批次时间 |
| start_local_id | \`>=0\` | 批次起始消息 |
| end_local_id | \`>= start_local_id\` | 批次结束消息 |
| session_id | 会话 rowid | 批次归属会话 |

#### deleteimgftsv0-messageftsv3sessiondeleteinfo-messageftsv4sessiondeleteinfo-values
对应表组 \`deleteImgFtsV0 / message_fts_v3_session_delete_info / message_fts_v4_session_delete_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| session_id | 会话 rowid | 删除区间归属会话 |
| start_local_id | \`>=0\` | 删除区间起点 |
| end_local_id | \`>= start_local_id\` | 删除区间终点 |
| db_time_stamp | 记录事件发生的 Unix 时间戳数值 | 删除批次时间 |

#### imgftsv0-values
对应表组 \`ImgFtsV0\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| session_id | 会话 rowid | 会话映射键 |
| local_id | 消息 local_id | 反查消息主键 |
| create_time | 记录事件发生的 Unix 时间戳数值（秒级） | 消息时间 |
| sort_seq | 毫秒序列 | 检索排序主键 |

#### messageftsv3content-values
对应表组 \`message_fts_v3_*_content\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数 rowid 主键 | 与 aux 行号对应的内容主键 |
| c0 | 主文本列 | 主检索内容 |
| c1 | 扩展列 | 扩展检索内容 |
| c2 | 扩展列 | 扩展检索内容 |
| c3 | 扩展列 | 扩展检索内容 |
| c4 | 扩展列 | 扩展检索内容 |
| c5 | 扩展列 | 扩展检索内容 |

#### messageftsv4content-values
对应表组 \`message_fts_v4_*_content\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 系统自动生成的递增式正整数 rowid 主键 | 与 aux 行号对应的内容主键 |
| c0 | 主文本列 | 主检索内容 |
| c1 | 扩展列 | 扩展检索内容 |
| c2 | 扩展列 | 扩展检索内容 |
| c3 | 扩展列 | 扩展检索内容 |
| c4 | 扩展列 | 扩展检索内容 |
| c5 | 扩展列 | 扩展检索内容 |
| c6 | 扩展列 | 扩展检索内容 |

#### fts-data-values
对应表组 \`FTS *_data\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 段块 ID | 倒排块主键 |
| block | 二进制块 | FTS 倒排索引数据 |

#### fts-docsize-values
对应表组 \`FTS *_docsize\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| id | 文档 ID | 文档长度记录主键 |
| sz | 编码二进制 | 文档长度统计数据 |

#### fts-config-values
对应表组 \`FTS *_config\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| k | 配置键 | FTS 配置主键 |
| v | 配置值 | FTS 配置内容 |

#### fts-idx-values
对应表组 \`FTS *_idx\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| segid | 段 ID | 倒排段编号 |
| term | 分词词项 | 倒排词条键 |
| pgno | 页号 | 倒排页定位 |

#### name2id-values
对应表组 \`name2id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 唯一文本 | 会话用户名映射键 |

#### fts-虚拟主表-values
对应表组 \`FTS 虚拟主表\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| 虚拟列集合 | 由 FTS 模块定义 | 全文检索入口 |
| 版本扫描顺序 | \`v4\` 优先 \`v3\` 兜底 | 检索命中优先级 |
| 时间过滤 | \`begin_timestamp * 1000\` \`end_timestamp * 1000\` | 与 \`sort_seq\` 毫秒序列对齐 |
| 结果时间还原 | \`create_time = sort_seq / 1000\` | 秒级时间回放 |
`,DT=`---
id: wechat-db-emoticon
title: emoticon.db 字段详解
subtitle: 表情资源字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# emoticon.db 字段详解

## 数据库作用

管理表情包元数据、下载状态及自定义表情的索引记录。

## 表与字段

### \`kNonStoreEmoticonTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| type | INTEGER 唯一索引 | 表情资源类型编码 | 微信内部扩展字段 => 表情类型枚举 |
| md5 | TEXT 唯一索引 | 表情内容 MD5 资源主检索键 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 => 非商店表情主键 |
| caption | TEXT | 表情文案 | 标准字符串形式的文本内容 => 表情文案 |
| product_id | TEXT 普通索引 | 表情包或商品 ID | 文本 ID => 归属包或商品标识 |
| aes_key | TEXT | 资源解密密钥 | 密钥字符串 => 表情加密下载解密键 |
| thumb_url | TEXT | 缩略图地址 | 标准格式的网络地址（URL） => 缩略图地址 |
| tp_url | TEXT | 预览图地址 | 标准格式的网络地址（URL） => 预览图地址 |
| auth_key | TEXT | 资源鉴权键 | 鉴权字符串 => 资源鉴权参数 |
| cdn_url | TEXT | CDN 下载地址 | 标准格式的网络地址（URL） => CDN 下载地址 |
| extern_url | TEXT | 外链地址 | 标准格式的网络地址（URL） => 外链优先地址 |
| extern_md5 | TEXT | 外链资源 MD5 | 标准的 32 位十六进制特征摘要 => 外链资源指纹 |
| encrypt_url | TEXT | 加密资源地址 | 标准格式的网络地址（URL） => 加密资源地址 |


### \`kStoreEmoticonCaptionsTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| package_id_ | TEXT 唯一索引 | 表情包 ID | 表情包 ID => 文案归属包 |
| md5_ | TEXT 唯一索引 普通索引 | 表情内容 MD5 释义检索键 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 => 文案命中键 |
| language_ | TEXT 唯一索引 | 语言代码 | 语言代码 => 多语言区分键 |
| caption_ | TEXT | 多语言表情文案 | 标准字符串形式的文本内容 => 多语言表情文案 |


### \`kStoreEmoticonFilesTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| package_id_ | TEXT 唯一索引 | 表情包 ID | 表情包 ID => 文件切片归属包 |
| md5_ | TEXT 唯一索引 普通索引 | 表情内容 MD5 | 32 位十六进制摘要 => 表情文件主键 |
| type_ | INTEGER | 资源类型编码 | 微信内部扩展字段 => 文件类型枚举 |
| sort_order_ | INTEGER | 包内排序序号 | 系统使用该数值进行升序排列，数值越小展示越靠前 => 包内展示顺序 |
| emoticon_size_ | INTEGER | 表情正文大小 | \`>0\` => 正文大小 字节 |
| emoticon_offset_ | INTEGER | 表情正文在包内偏移 | \`>=0\` => 正文在包内偏移 |
| thumb_size_ | INTEGER | 缩略图大小 | \`>=0\` => 缩略图大小 字节 |
| thumb_offset_ | INTEGER | 缩略图在包内偏移 | \`>=0\` => 缩略图在包内偏移 |


### \`kStoreEmoticonPackageTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| package_id_ | TEXT 唯一索引 | 表情包 ID | 表情包 ID => 包主键 |
| package_name_ | TEXT | 表情包名称 | 标准字符串形式的文本内容 => 包名称 |
| payment_status_ | INTEGER | 付费状态 | 微信内部扩展字段 => 付费状态枚举 |
| download_status_ | INTEGER | 下载状态 | 微信内部扩展字段 => 下载状态枚举 |
| install_time_ | INTEGER | 安装时间戳 | 记录事件发生的 Unix 时间戳数值 => 安装时间 |
| remove_time_ | INTEGER | 卸载时间戳 | 记录事件发生的 Unix 时间戳数值 => 卸载时间 |
| sort_order_ | INTEGER | 展示排序 | 用于前端面板界面的展示排序参考值 => 面板展示顺序 |
| introduction_ | TEXT | 简介文本 | 标准字符串形式的文本内容 => 简介 |
| full_description_ | TEXT | 完整说明文本 | 标准字符串形式的文本内容 => 完整说明 |
| copyright_ | TEXT | 版权信息 | 标准字符串形式的文本内容 => 版权信息 |
| author_ | TEXT | 作者信息 | 标准字符串形式的文本内容 => 作者信息 |
| store_icon_url_ | TEXT | 商店图标地址 | 标准格式的网络地址（URL） => 商店图标 |
| panel_url_ | TEXT | 面板资源地址 | 标准格式的网络地址（URL） => 面板资源地址 |


### \`kCustomEmoticonOrderTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| md5 | TEXT 唯一索引 | 自定义表情排序键 | 32 位十六进制摘要 => 自定义表情排序键 |


### \`kFavEmoticonOrderTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| md5 | TEXT 唯一索引 | 收藏表情排序键 | 32 位十六进制摘要 => 收藏表情排序键 |


### \`kExpressRecentUseEemoticonTable\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| Key | TEXT 主键 唯一索引 | 最近使用配置键 | 配置键名 => 最近使用记录主键 |
| ValueInt64 | INTEGER | 整型配置值 | 整型值 => 整型配置承载位 |
| ValueDouble | REAL | 浮点配置值 | 浮点值 => 浮点配置承载位 |
| ValueStdStr | TEXT | 字符串配置值 | 字符串值 => 字符串配置承载位 |
| ValueBlob | BLOB | 微信内部扩展字段 | 微信内部扩展字段 => 二进制配置承载位 |

## 字段取值详解

#### knonstoreemoticontable-values
对应表 \`kNonStoreEmoticonTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| type | 微信内部扩展字段 | 表情类型枚举 |
| md5 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 | 非商店表情主键 |
| caption | 标准字符串形式的文本内容 | 表情文案 |
| product_id | 文本 ID | 归属包或商品标识 |
| aes_key | 密钥字符串 | 表情加密下载解密键 |
| thumb_url | 标准格式的网络地址（URL） | 缩略图地址 |
| tp_url | 标准格式的网络地址（URL） | 预览图地址 |
| auth_key | 鉴权字符串 | 资源鉴权参数 |
| cdn_url | 标准格式的网络地址（URL） | CDN 下载地址 |
| extern_url | 标准格式的网络地址（URL） | 外链优先地址 |
| extern_md5 | 标准的 32 位十六进制特征摘要 | 外链资源指纹 |
| encrypt_url | 标准格式的网络地址（URL） | 加密资源地址 |

#### kstoreemoticoncaptionstable-values
对应表 \`kStoreEmoticonCaptionsTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| package_id_ | 表情包 ID | 文案归属包 |
| md5_ | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 | 文案命中键 |
| language_ | 语言代码 | 多语言区分键 |
| caption_ | 标准字符串形式的文本内容 | 多语言表情文案 |

#### kstoreemoticonfilestable-values
对应表 \`kStoreEmoticonFilesTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| package_id_ | 表情包 ID | 文件切片归属包 |
| md5_ | 32 位十六进制摘要 | 表情文件主键 |
| type_ | 微信内部扩展字段 | 文件类型枚举 |
| sort_order_ | 系统使用该数值进行升序排列，数值越小展示越靠前 | 包内展示顺序 |
| emoticon_size_ | \`>0\` | 正文大小 字节 |
| emoticon_offset_ | \`>=0\` | 正文在包内偏移 |
| thumb_size_ | \`>=0\` | 缩略图大小 字节 |
| thumb_offset_ | \`>=0\` | 缩略图在包内偏移 |

#### kstoreemoticonpackagetable-values
对应表 \`kStoreEmoticonPackageTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| package_id_ | 表情包 ID | 包主键 |
| package_name_ | 标准字符串形式的文本内容 | 包名称 |
| payment_status_ | 微信内部扩展字段 | 付费状态枚举 |
| download_status_ | 微信内部扩展字段 | 下载状态枚举 |
| install_time_ | 记录事件发生的 Unix 时间戳数值 | 安装时间 |
| remove_time_ | 记录事件发生的 Unix 时间戳数值 | 卸载时间 |
| sort_order_ | 用于前端面板界面的展示排序参考值 | 面板展示顺序 |
| introduction_ | 标准字符串形式的文本内容 | 简介 |
| full_description_ | 标准字符串形式的文本内容 | 完整说明 |
| copyright_ | 标准字符串形式的文本内容 | 版权信息 |
| author_ | 标准字符串形式的文本内容 | 作者信息 |
| store_icon_url_ | 标准格式的网络地址（URL） | 商店图标 |
| panel_url_ | 标准格式的网络地址（URL） | 面板资源地址 |

#### kcustomemoticonordertable-values
对应表 \`kCustomEmoticonOrderTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| md5 | 32 位十六进制摘要 | 自定义表情排序键 |

#### kfavemoticonordertable-values
对应表 \`kFavEmoticonOrderTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| md5 | 32 位十六进制摘要 | 收藏表情排序键 |

#### kexpressrecentuseeemoticontable-values
对应表 \`kExpressRecentUseEemoticonTable\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| Key | 配置键名 | 最近使用记录主键 |
| ValueInt64 | 整型值 | 整型配置承载位 |
| ValueDouble | 浮点值 | 浮点配置承载位 |
| ValueStdStr | 字符串值 | 字符串配置承载位 |
| ValueBlob | 微信内部扩展字段 | 二进制配置承载位 |
`,OT=`---
id: wechat-db-media
title: media_*.db 字段详解
subtitle: 语音数据字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# media_*.db 字段详解

## 数据库作用

管理语音消息、媒体分片及增量同步游标，是富媒体通信的底层支撑组件。

## 表与字段

### \`VoiceInfo\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| chat_name_id | INTEGER 唯一索引 普通索引 | 会话 rowid 关联 \`Name2Id.rowid\` | 命中 \`Name2Id.rowid\` => 语音记录归属会话 |
| create_time | INTEGER 唯一索引 | 语音创建时间 用于时间窗定位语音数据 | 记录事件发生的 Unix 时间戳数值（秒级） => 语音消息时间主键之一；查询时常用 \`create_time ± 5\` 秒窗口 => 兼容时间抖动匹配 |
| local_id | INTEGER 唯一索引 | 对应消息 local_id | \`>0\` 常见 => 消息 local_id 关联键 |
| svr_id | INTEGER 普通索引 | 服务端语音 ID 优先用于精准命中语音数据 | \`>0\` => 服务端语音 ID 最强匹配键 |
| voice_data | BLOB | 语音二进制正文 | 非空二进制 => 语音正文数据 |
| data_index | TEXT 默认 '0' 唯一索引 | 同一条语音的分片序号 用于多分片合并 | \`'0'\` => 单分片语音或首分片；其他字符串序号 => 后续语音分片序号 |


### \`Name2Id\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| user_name | TEXT 主键 唯一索引 | 用户名到 rowid 的映射键 为 \`chat_name_id\` 提供反查关系 | 标准字符串形式的文本内容 => 用户名到 rowid 的映射 |


### \`TimeStamp\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| timestamp | INTEGER | 媒体库时间游标 用于增量同步与扫描断点 | 记录事件发生的 Unix 时间戳数值 => 媒体库增量同步游标 |

## 字段取值详解

#### voiceinfo-values
对应表 \`VoiceInfo\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| chat_name_id | 命中 \`Name2Id.rowid\` | 语音记录归属会话 |
| create_time | 记录事件发生的 Unix 时间戳数值（秒级） | 语音消息时间主键之一 |
| create_time | 查询时常用 \`create_time ± 5\` 秒窗口 | 兼容时间抖动匹配 |
| local_id | \`>0\` 常见 | 消息 local_id 关联键 |
| svr_id | \`>0\` | 服务端语音 ID 最强匹配键 |
| voice_data | 非空二进制 | 语音正文数据 |
| data_index | \`'0'\` | 单分片语音或首分片 |
| data_index | 其他字符串序号 | 后续语音分片序号 |

#### name2id-values
对应表 \`Name2Id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| user_name | 标准字符串形式的文本内容 | 用户名到 rowid 的映射 |

#### timestamp-values
对应表 \`TimeStamp\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| timestamp | 记录事件发生的 Unix 时间戳数值 | 媒体库增量同步游标 |
`,MT=`---
id: wechat-db-hardlink
title: hardlink.db 字段详解
subtitle: 图片与视频映射字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# hardlink.db 字段详解

## 数据库作用

建立资源到本地物理文件路径的映射，通过硬链接技术优化跨会话资源的存储与复用效率。

## 表与字段

### \`image_hardlink_info_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [md5_hash](#imagehardlinkinfov4-values) | INTEGER 普通索引 | MD5 的整型哈希值 用于快速定位 |
| [md5](#imagehardlinkinfov4-values) | TEXT | 资源内容 MD5 |
| [type](#imagehardlinkinfov4-values) | INTEGER | 资源类型编码 |
| [file_name](#imagehardlinkinfov4-values) | TEXT | 附件文件名 |
| [file_size](#imagehardlinkinfov4-values) | INTEGER | 文件大小 字节 |
| [modify_time](#imagehardlinkinfov4-values) | INTEGER 普通索引 | 文件更新时间戳 |
| [dir1](#imagehardlinkinfov4-values) | INTEGER 普通索引 | 一级目录 rowid |
| [dir2](#imagehardlinkinfov4-values) | INTEGER | 二级目录 rowid |
| [_rowid_](#imagehardlinkinfov4-values) | INTEGER 主键 | 硬链记录主键 |
| [extra_buffer](#imagehardlinkinfov4-values) | BLOB | 微信内部扩展字段 |


### \`video_hardlink_info_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [md5_hash](#videohardlinkinfov4-values) | INTEGER 普通索引 | MD5 的整型哈希值 |
| [md5](#videohardlinkinfov4-values) | TEXT | 视频内容 MD5 |
| [type](#videohardlinkinfov4-values) | INTEGER | 资源类型编码 |
| [file_name](#videohardlinkinfov4-values) | TEXT | 视频文件名 |
| [file_size](#videohardlinkinfov4-values) | INTEGER | 文件大小 字节 |
| [modify_time](#videohardlinkinfov4-values) | INTEGER 普通索引 | 文件更新时间戳 |
| [dir1](#videohardlinkinfov4-values) | INTEGER 普通索引 | 一级目录 rowid |
| [dir2](#videohardlinkinfov4-values) | INTEGER | 二级目录 rowid |
| [_rowid_](#videohardlinkinfov4-values) | INTEGER 主键 | 硬链记录主键 |
| [extra_buffer](#videohardlinkinfov4-values) | BLOB | 微信内部扩展字段 |


### \`file_hardlink_info_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [md5_hash](#filehardlinkinfov4-values) | INTEGER 普通索引 | MD5 的整型哈希值 |
| [md5](#filehardlinkinfov4-values) | TEXT | 文件内容 MD5 |
| [type](#filehardlinkinfov4-values) | INTEGER | 资源类型编码 |
| [file_name](#filehardlinkinfov4-values) | TEXT | 文件名 |
| [file_size](#filehardlinkinfov4-values) | INTEGER | 文件大小 字节 |
| [modify_time](#filehardlinkinfov4-values) | INTEGER 普通索引 | 文件更新时间戳 |
| [dir1](#filehardlinkinfov4-values) | INTEGER 普通索引 | 一级目录 rowid |
| [dir2](#filehardlinkinfov4-values) | INTEGER | 二级目录 rowid |
| [_rowid_](#filehardlinkinfov4-values) | INTEGER 主键 | 硬链记录主键 |
| [extra_buffer](#filehardlinkinfov4-values) | BLOB | 微信内部扩展字段 |


### \`dir2id\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [username](#dir2id-values) | TEXT 主键 唯一索引 | 目录段名称 通过 rowid 与 \`dir1\` \`dir2\` 建立映射 |


### \`file_checkpoint_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [month_id](#filecheckpointv4-values) | INTEGER 主键 | 文件扫描月份分桶检查点 |


### \`video_checkpoint_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [month_id](#videocheckpointv4-values) | INTEGER 主键 | 视频扫描月份分桶检查点 |


### \`talker_checkpoint_v4\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [talker_id](#talkercheckpointv4-values) | INTEGER 主键 | 会话 rowid 检查点键 |
| [month_id](#talkercheckpointv4-values) | INTEGER 普通索引 | 对应月份分桶 |


### \`db_info\`

| 字段 | 结构 | 作用与实际用途 |
|---|---|---|
| [Key](#dbinfo-values) | TEXT 主键 唯一索引 | 配置键名 |
| [ValueInt64](#dbinfo-values) | INTEGER | 整型配置值 |
| [ValueDouble](#dbinfo-values) | REAL | 浮点配置值 |
| [ValueStdStr](#dbinfo-values) | TEXT | 字符串配置值 |
| [ValueBlob](#dbinfo-values) | BLOB | 微信内部扩展字段 |

## 字段取值详解

#### imagehardlinkinfov4-values
对应表 \`image_hardlink_info_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| md5_hash | 与 \`md5\` 对应的整型哈希 | 用于快速缩小检索范围 再由 \`md5\` 做精确确认 |
| md5 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 | 图片资源主键 用于反查附件路径 |
| type | 微信内部扩展字段 | 资源类型枚举位 暂未确定公开语义 |
| file_name | 常见为 \`*.dat\` | 附件落盘文件名 参与最终路径拼接 |
| file_size | \`>0\` | 图片文件大小 字节 |
| modify_time | 记录时间事件的 Unix 时间戳数值 | 文件最后修改时间 |
| dir1 | \`>0\` 且命中 \`dir2id.rowid\` | 一级目录段索引 |
| dir2 | \`>0\` 且命中 \`dir2id.rowid\` | 二级目录段索引 |
| _rowid_ | 系统自动生成的递增式正整数主键 | 记录主键 |
| extra_buffer | 微信内部扩展字段 | 微信内部扩展数据 |

#### videohardlinkinfov4-values
对应表 \`video_hardlink_info_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| md5_hash | 与 \`md5\` 对应的整型哈希 | 视频硬链快速检索键 |
| md5 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 | 视频资源主键 |
| type | 微信内部扩展字段 | 资源类型枚举位 暂未确定公开语义 |
| file_name | 常见形式 \`md5.ext\` | 用于派生真实视频索引键 去扩展名后得到 \`resolved_md5\` |
| file_size | \`>0\` | 视频文件大小 字节 |
| modify_time | 记录时间事件的 Unix 时间戳数值 | 视频文件最后修改时间 |
| dir1 | \`>0\` 且命中 \`dir2id.rowid\` | 一级目录段索引 |
| dir2 | \`>0\` 且命中 \`dir2id.rowid\` | 二级目录段索引 |
| _rowid_ | 系统自动生成的递增式正整数主键 | 记录主键 |
| extra_buffer | 微信内部扩展字段 | 微信内部扩展数据 |

#### filehardlinkinfov4-values
对应表 \`file_hardlink_info_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| md5_hash | 与 \`md5\` 对应的整型哈希 | 文件硬链快速检索键 |
| md5 | 采用 32 位十六进制表示的特征摘要，匹配时不区分大小写 | 文件资源主键 |
| type | 微信内部扩展字段 | 资源类型枚举位 暂未确定公开语义 |
| file_name | 文件名文本 | 文件落盘名称 |
| file_size | \`>0\` | 文件大小 字节 |
| modify_time | 记录时间事件的 Unix 时间戳数值 | 文件最后修改时间 |
| dir1 | \`>0\` 且命中 \`dir2id.rowid\` | 一级目录段索引 |
| dir2 | \`>0\` 且命中 \`dir2id.rowid\` | 二级目录段索引 |
| _rowid_ | 系统自动生成的递增式正整数主键 | 记录主键 |
| extra_buffer | 微信内部扩展字段 | 微信内部扩展数据 |

#### dir2id-values
对应表 \`dir2id\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 目录段字符串 | 由 \`rowid\` 被 \`dir1\` \`dir2\` 引用 参与拼接 \`msg/attach/<dir1>/<dir2>/...\` |

#### filecheckpointv4-values
对应表 \`file_checkpoint_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| month_id | 月份分桶键 | 文件扫描进度检查点 便于增量补扫 |

#### videocheckpointv4-values
对应表 \`video_checkpoint_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| month_id | 月份分桶键 | 视频扫描进度检查点 |

#### talkercheckpointv4-values
对应表 \`talker_checkpoint_v4\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| talker_id | 会话 rowid | 按会话记录扫描进度 |
| month_id | 月份分桶键 | 会话维度的分桶检查点 |

#### dbinfo-values
对应表 \`db_info\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| Key | 配置键名 | 配置项主键 |
| ValueInt64 | 整型值 | 整型配置承载位 |
| ValueDouble | 浮点值 | 浮点配置承载位 |
| ValueStdStr | 字符串值 | 字符串配置承载位 |
| ValueBlob | 微信内部扩展字段 | 二进制配置承载位 |
`,LT=`---
id: wechat-db-head-image
title: head_image.db 字段详解
subtitle: 头像字段释义
articleRole: sub
parentId: wechat-db-structure-main
link: '#'
---
# head_image.db 字段详解

## 数据库作用

记录联系人与群聊的头像二进制数据及更新标记

## 表与字段

### \`head_image\`

| 字段 | 结构 | 作用与实际用途 | 详细描述 |
|---|---|---|---|
| username | TEXT 主键 唯一索引 | 联系人唯一标识 头像主键 | 账号标识文本（待实库核对） => 头像缓存主键 |
| md5 | TEXT | 头像内容 MD5 摘要 | 采用标准的 32 位十六进制特征摘要 => 头像内容指纹 |
| image_buffer | BLOB | 头像原始二进制数据 | 非空二进制 => 本地头像缓存可直接回填；空值 => 需回退 URL 或远端拉取 |
| update_time | INTEGER | 头像更新时间戳 | 记录事件的 Unix 时间戳数值，值越大代表越新 => 头像缓存版本时间 |

## 字段取值详解

#### headimage-values
对应表 \`head_image\`

| 字段 | 取值 | 用途与实际意义 |
|---|---|---|
| username | 账号标识文本（待实库核对） | 头像缓存主键 |
| md5 | 采用标准的 32 位十六进制特征摘要 | 头像内容指纹 |
| image_buffer | 非空二进制 | 本地头像缓存可直接回填 |
| image_buffer | 空值 | 需回退 URL 或远端拉取 |
| update_time | 记录事件的 Unix 时间戳数值，值越大代表越新 | 头像缓存版本时间 |
`,UT=`---
id: wechat-directory-storage-location-analysis
title: 微信目录存放位置解析
subtitle: 对于数据库结构的总结
articleRole: main
link: '#'
---

## 总览

微信主要的目录分为数据库目录和聊天资源目录

## 根目录

1. 默认根目录名以 \`xwechat_files\` 为主。
2. 根目录下会包含账号目录，账号目录大多以wxid附加_xxxx的四位随机数作为文件夹名，少数以自定义微信号附加_xxxx的四位随机数作为文件夹名，还有 \`all_users\` 一类公共目录。
3. 对于账号目录，只需判断其是否存在 \`db_storage\` 文件夹即可，存在这个文件夹的就是账号目录

## 主要数据库的位置

1. \`message_*.db\` 位于 \`db_storage/message\` 目录下，文件名以 \`message_\` 开头，记录了所有的聊天记录信息
2. \`media_*.db\` 位于 \`db_storage/Media\` 目录下，文件名以 \`media_\` 开头，记录了所有的媒体文件信息
3. \`contact.db\` 位于 \`db_storage/Contact\` 目录下，记录了所有的联系人信息
4. \`emoticon.db\` 位于 \`db_storage/emoticon\` 目录下，记录了所有的表情信息
5. \`message_fts.db\` 位于 \`db_storage/message\` 目录下，记录了所有的聊天记录索引信息
6. \`head_image.db\` 位于 \`db_storage/head_image\` 目录下，记录了所有的头像信息
7. \`hardlink.db\` 位于 \`db_storage/hardlink\` 目录下，记录了所有的硬链接信息，用于快速寻找图片和视频等的本地缓存
8. \`sns.db\` 位于 \`db_storage/sns\` 目录下，记录了所有的朋友圈信息

## 目录模型

一般的目录结构如下：

\`\`\`text
{root}
└── {account}
    ├── db_storage
    │   ├── session/session.db
    │   ├── message
    │   │   ├── message_*.db
    │   │   └── message_fts.db
    │   ├── emoticon
    │   │   └── emoticon.db
    │   ├── head_image
    │   │   └── head_image.db
    │   ├── hardlink
    │   │   └── hardlink.db
    │   └── sns
    │       └── sns.db
    └── msg
        ├── attach 存储了聊天接收的图片[以.dat加密存储，解密详见后文]
        ├── file 存储了聊天传输的文件[未加密]
        ├── video 存储了聊天接收的视频[未加密]
        └── migrate 不知道干什么的
\`\`\`
`,BT=`---
id: wechat-legacy-chat-image-dat-decrypt
title: 聊天图片 DAT 解密机制
subtitle: 从 .dat 到可查看图片的版本识别、分段解密与格式还原
articleRole: sub
parentId: 02-核心解析机制
link: '#'
---

# 聊天图片 DAT 解密机制

微信聊天图片在本地通常不是直接的 \`.jpg/.png\`，而是被保存为 \`.dat\`。  
想要正确还原图片，你需要这样：

1. 判断这份 \`.dat\` 属于哪种版本。
2. 按该版本规则做 AES/XOR 解密。
3. 对结果做图片格式识别（部分图片会做 \`wxgf\` 封装，需要特殊处理）。

## 1. 解密前需要准备什么

1. 一份图片 \`.dat\` 文件
2. \`xorKey\`（1 字节数值，0~255）
3. \`aesKey\`（16 字节 ASCII；仅 V2 必需）

说明：

1. 旧版（V3）只用 XOR。
2. V1/V2 是“头部描述 + AES 段 + 明文段 + XOR 尾段”的复合结构。
3. V1 的 AES 密钥是固定值 \`cfcd208495d565ef\`；V2 使用账号相关 AES 密钥。

## 2. 先判断 DAT 版本（必须）

读取文件前 6 字节：

1. \`07 08 56 31 08 07\` -> V1
2. \`07 08 56 32 08 07\` -> V2
3. 其他 -> V3（旧版）

## 3. V3：全文件 XOR 解密

V3 最直接：

\`plain[i] = cipher[i] XOR xorKey\`

做完整文件逐字节 XOR 后，通常就能直接得到 JPG/PNG/GIF/WebP 头。

## 4. V1 / V2：分段解密（重点）

### 4.1 数据布局

V1/V2 前 15 字节是头：

1. \`header[0:6]\`：版本魔数
2. \`header[6:10]\`：\`aesSize\`（小端 int32）
3. \`header[10:14]\`：\`xorSize\`（小端 int32）
4. \`header[15...]\`：负载数据 \`payload\`

\`payload\` 再拆为三段：

1. \`aesData\`：前段 AES 密文（长度需要按 16 字节块对齐）
2. \`rawData\`：中段原样数据
3. \`xorTail\`：末段 XOR 数据（长度为 \`xorSize\`）

### 4.2 AES 段的逻辑

先算对齐后长度：

\`\`\`text
remainder = aesSize % 16
alignedAesSize = aesSize + (16 - remainder)
如果 remainder == 0，仍需 +16（PKCS#7 满块填充）
\`\`\`

然后从 \`payload\` 开头截取 \`alignedAesSize\` 字节作为 \`aesData\`。

### 4.3 AES 段如何解密

1. 算法：\`AES-128-ECB\`
2. 密钥：16 字节 ASCII
3. V1 固定使用 \`cfcd208495d565ef\`；V2 使用你准备好的 \`aesKey\`
4. 关闭自动填充
5. 解密后执行严格 PKCS#7 去填充

### 4.4 XOR 尾段怎么解密

\`payload\` 去掉 \`aesData\` 后剩下 \`remaining\`。  
其中最后 \`xorSize\` 字节是 \`xorTail\`：

\`xorPlain[i] = xorTail[i] XOR xorKey\`

\`remaining\` 前面那部分是 \`rawData\`，不做处理。

### 4.5 大功告成

最终原图二进制：

\`plain = unpaddedAes + rawData + xorPlain\`

### 4.6 伪代码

\`\`\`text
if V3:
  plain = xor_all(cipher, xorKey)
else:
  header = cipher[0:0x0F]
  payload = cipher[0x0F:]
  aesSize = le_i32(header[6:10])
  xorSize = le_i32(header[10:14])
  alignedAesSize = align_pkcs7(aesSize, 16)

  aesData = payload[0:alignedAesSize]
  decAes = AES-128-ECB-Decrypt(aesData, aesKey)
  unpaddedAes = strict_pkcs7_unpad(decAes)

  remaining = payload[alignedAesSize:]
  rawData = remaining[0:len(remaining)-xorSize]
  xorTail = remaining[len(remaining)-xorSize:]
  xorPlain = xor_each(xorTail, xorKey)

  plain = unpaddedAes + rawData + xorPlain
\`\`\`

## 5. 输出格式判断

解密后先看文件头：

1. \`FF D8 FF\` -> JPG
2. \`89 50 4E 47\` -> PNG
3. \`47 49 46\` -> GIF
4. \`52 49 46 46 .... 57 45 42 50\` -> WebP

按命中的头写对应后缀即可。

## 6. wxgf：解密后仍打不开时怎么处理

如果解密后前 4 字节是 \`77 78 67 66\`（\`wxgf\`），说明它不是普通图片。  
常见处理顺序：

1. 在前几 KB 内先尝试搜内嵌 JPG/PNG 头，命中则从该偏移截出。
2. 若没有内嵌头，提取内部 HEVC NALU 数据。
3. 用 ffmpeg 等工具把 HEVC 转成 JPG/PNG。

所以解密成功但无法直接预览在 \`wxgf\` 下是正常现象，不代表密钥错误。`,GT=`---
id: wechat-legacy-sns-parse
title: 朋友圈解析机制
subtitle: 从 SnsTimeLine 原始记录到可读帖子、媒体与互动信息
articleRole: sub
parentId: 02-核心解析机制
link: '#'
---

# 朋友圈解析机制

朋友圈解析的目标很简单：  
把数据库里的一条原始记录，转换成“可读帖子对象”。

## 1. 最小输入

从 \`sns.db\` 内的 \`SnsTimeLine\` 表中提取这些字段：

1. \`tid\`
2. \`user_name\`
3. \`content\`

## 2. 如何通过tid推出时间

\`tid\` 可以直接反推时间：

\`createTime = (tid >> 23) / 1000\`

所以按时间区间查询时，优先用 \`tid\` 边界过滤，而不是先把所有 XML 全量解析后再筛选。

## 3. 一条朋友圈内可以提取的内容

从 \`content\` 的 \`TimelineObject\` 里提取：

1. 帖子 ID（唯一标识）
2. 发布者
3. 正文文本（\`contentDesc\`）
4. 帖子类型（图文/视频）

## 4. 媒体字段的读取方式

每个 \`media\` 节点建议统一提取：

1. \`url\`
2. \`thumb\`
3. \`md5\`
4. \`token\`
5. \`key\`
6. \`enc_idx\`

这些字段就是后续媒体下载与解密的输入。

## 5. LivePhoto 的单独处理逻辑

如果 \`media\` 内有 \`LivePhoto/liveMedia\`：

1. 把静态图和实况视频当成两条媒体。
2. 实况视频走视频下载/解密链路，不要按静态图处理。

## 6. 评论与点赞怎么还原

互动信息通常在 \`LocalExtraInfo\`：

1. 点赞：点赞用户名列表
2. 评论：评论内容、评论者、被回复对象

评论建议至少输出：

1. \`id\`
2. \`username\`
3. \`nickname\`
4. \`content\`
5. \`ref_comment_id\`
6. \`ref_username\`
7. \`ref_nickname\`

## 7. URL 归一化

为提高后续下载成功率，建议统一：

1. \`http://\` -> \`https://\`
2. 图片 \`/150\` -> \`/0\`（优先原图）
3. 无 token 时补 \`token=<token>&idx=1\`

## 8. 去重规则

同一帖子可能出现重复记录，建议用帖子 ID 去重：

1. 先按 \`tid DESC\` 读取。
2. 同 ID 只保留第一条（通常就是最新的一条）。

`,IT=`---
id: wechat-legacy-sns-decrypt-download
title: 朋友圈媒体下载与解密
subtitle: 图片、视频、LivePhoto 与评论表情的下载与还原流程
articleRole: sub
parentId: 02-核心解析机制
link: '#'
---

# 朋友圈媒体下载与解密

把朋友圈里的媒体 URL 变成本地可查看文件要怎么做呢？

## 1. 你需要的收集的数据

1. \`url\`
2. \`token\`（可选）
3. \`key\`（可选，常用于媒体流 XOR）
4. \`enc_idx\`（可选）

评论中的表情还需要：

1. \`encrypt_url\`
2. \`aes_key\`

## 2. 下载前先做 URL 归一化

1. \`http://\` 统一改为 \`https://\`
2. 非视频图片 URL 把 \`/150\` 升级为 \`/0\`
3. 缺 \`token\` 时补 \`token=<token>&idx=1\`
4. 视频 URL 拼 token 时保留原 query

## 3. 先判断媒体类型

1. 帖子类型是视频（如 type=15）优先当视频处理。
2. URL 命中 \`snsvideodownload\` / \`video\` / \`.mp4\` 当视频。
3. URL 包含 \`vweixinthumb\` 仅视为缩略图，不当主视频。
4. 命中 \`LivePhoto\` 时，额外生成一条实况视频任务。

## 4. 图片下载与解密

### 4.1 触发解密条件

当满足以下任一条件，且 \`key\` 可用时进入解密：

1. 响应头 \`x-enc = 1\`
2. XML中明确给出了 \`key\`

### 4.2 解密方式

图片链路使用基于 \`key\` 的 ISAAC64 keystream，然后做逐字节 XOR：

\`plain[i] = cipher[i] XOR keystream[i]\`

图片会对全长度做 XOR。

### 4.3 成功判定

解密后命中常见图片头（JPG/PNG/GIF/WEBP）即通过。

## 5. 视频与 LivePhoto 解密

视频和实况视频走同一条链路：

1. 先完整下载到临时文件。
2. 生成 128KB keystream。
3. 仅对前 \`min(fileLen, 128KB)\` 字节做 XOR。
4. 其余字节保持原样。

快速校验：偏移 \`4..7\` 应为 \`ftyp\`。

## 6. 评论表情

评论里的表情是 \`encrypt_url + aes_key\` 的组合。  
处理顺序：

1. 先尝试把响应当明文图片直接识别。
2. 若不是明文，再尝试 AES 解密。

AES 建议按多布局/多模式依次尝试：

1. AES-GCM（多 nonce/tag 布局）
2. AES-CBC
3. AES-ECB

解密成功后按图片头决定后缀并落盘。

## 7. 缓存策略

媒体下载建议做 URL 级缓存：

1. 同一 URL 命中缓存直接复用。
2. 仅在未命中时重新请求网络。

## 8. 常见的一些失败

1. 403：token 拼接错误或缺失。
2. 图片打不开：把非加密内容误解密，或 key 不是有效数字键。
3. 视频不可播：未做前 128KB 解密，或 key 错误。
4. LivePhoto 丢失：只处理了静态图，漏了 live video 链路。
`,XT=`---
id: wechat-legacy-chat-voice-decrypt
title: 聊天语音解密机制
subtitle: 从 Msg_* 语音消息到 VoiceInfo 原始语音的跨库定位链路
articleRole: sub
parentId: 02-核心解析机制
link: '#'
---
# 聊天语音解密机制

微信聊天中的语音消息并不是“在消息行里直接带完整音频”。消息表负责记录“这是一条语音、它属于谁、发生在什么时候”，真正的语音二进制通常存放在媒体库。  
因此，语音解密/还原本质是一个**跨库定位过程**。

## 1. 语音为什么要跨库定位

在微信本地数据库中可以把职责分为两层：

1. \`message_*.db / Msg_*\`：消息索引层，保存消息类型、时间、会话、发送者等“索引信息”
2. \`media_*.db / VoiceInfo*\`：媒体正文层，保存语音二进制与媒体侧索引键

这意味着要拿到某一条语音的真实数据，必须先从消息层提取定位键，再去媒体层命中记录。

## 2. 从消息表提取哪些字段

对于 \`Msg_*\` 中的语音消息，关键字段通常是：

1. \`local_type = 34\`：确认它是语音消息
2. \`local_id\`：会话内消息主键
3. \`server_id\`：服务端消息 ID（命中能力最强）
4. \`create_time\`：时间键（用于时间窗匹配）
5. \`real_sender_id\`（或可还原出的发送者用户名）：用于群聊场景区分具体成员

其中 \`local_type\` 是筛选条件，\`local_id/server_id/create_time/发送者\` 才是后续去媒体库定位的核心输入。

## 3. 从消息键映射到语音键

消息侧与语音侧的常见映射关系如下：

| 消息侧（Msg_*） | 语音侧（VoiceInfo*） | 作用 |
|---|---|---|
| \`local_type = 34\` | 无直接对应 | 先筛出语音消息 |
| \`local_id\` | \`local_id\` 或 \`msg_local_id\` | 会话内定位键 |
| \`server_id\` | \`svr_id\` 或 \`msg_svr_id\` | 强一致定位键 |
| \`create_time\` | \`create_time/time\` | 时间窗定位键 |
| \`real_sender_id\` / \`sender_username\` | \`chat_name_id\`（经 Name2Id 映射） | 群聊归属定位键 |

重点在最后一行：  
\`chat_name_id\` 通常不是明文用户名，而是 \`Name2Id\` 表里的 \`rowid\`。  
因此在群聊里，经常要先“用户名 -> rowid”，再与语音表关联。

## 4. 微信侧常见定位顺序

为了减少误命中，一般按这个顺序命中语音记录：

1. \`svr_id\` 精确命中
2. \`chat_name_id + create_time\`（可叠加 \`local_id\`）
3. \`local_id + 附加保护条件\`
4. 仅 \`create_time\` 时间窗兜底

时间匹配常见会用 \`create_time ± 5 秒\`，用于容忍客户端写入与同步过程中的细小时间偏差。


## 5. 还原到可播放音频

命中 \`VoiceInfo\` 后拿到的是语音二进制（Silk 编码），仍需做音频层还原：

1. 提取语音 BLOB
2. 执行 Silk 解码得到 PCM
3. 封装为 WAV 等通用格式，供播放或转写


`,HT=`---
id: wechat-store-emoji-parse-fallback
title: 商店表情解析与无 URL 处理
subtitle: 从消息列提取 md5/url，到 emoticon.db 回填与本地缓存兜底
articleRole: sub
parentId: 02-核心解析机制
link: '#'
---

# 商店表情解析与无 URL 处理

微信聊天里的表情消息（\`local_type = 47\`）通常不是“消息里直接放完整图片”，而是放一组索引字段。  
你要做的是先从消息提取索引，再用 \`md5\` 去定位可下载地址或本地缓存。

## 1. 先从消息列提取 5 个关键字段

一条表情消息里常见这 5 个字段：

1. \`md5\`：表情主键，后续定位都靠它
2. \`cdnurl\`：可直接下载的主地址
3. \`thumburl\`：缩略图地址
4. \`encrypturl\`：加密地址（有些消息会给）
5. \`aeskey\`：配套密钥（有些消息会给）

这一步的目标是得到：

1. 至少有 \`md5\`
2. 最好同时有 \`cdnurl\`

## 2. 表情的标准解析链路

当消息本身带 \`cdnurl\` 时，流程最短：

1. 用 \`cdnurl\` 下载表情文件
2. 用 \`md5\` 作为稳定文件名或索引键
3. 按文件头判断格式（GIF/PNG/JPG/WEBP），确定后缀

如果你还需要“表情语义文案”（例如把表情渲染成“[让我看看]”这类文本），可在 \`emoticon.db\` 里按 \`md5\` 查：

1. \`kStoreEmoticonCaptionsTable.md5_\` 对应 \`caption_\`

## 3. 没有标记 URL 的表情包怎么处理

很多转发/历史消息只给 \`md5\`，不带 \`cdnurl\`。这时按下面顺序处理：

1. 先查 \`emoticon.db\` 的 \`kNonStoreEmoticonTable\`，用 \`md5\` 回填 \`cdn_url\`
2. 若数据库也没命中，再去本地表情缓存目录按 \`md5\` 找文件
3. 两者都失败，则这条表情当前无法恢复正文（只能保留消息占位）

\`emoticon.db\` 常见位置是：\`账号目录/db_storage/emoticon/emoticon.db\`

SQL示例：

\`\`\`sql
SELECT cdn_url
FROM kNonStoreEmoticonTable
WHERE md5 = '你的32位md5'
COLLATE NOCASE
LIMIT 1;
\`\`\`

查询示例：

\`\`\`sql
SELECT caption_
FROM kStoreEmoticonCaptionsTable
WHERE md5_ = '你的32位md5'
COLLATE NOCASE
LIMIT 1;
\`\`\`

## 4. 本地缓存兜底怎么做

当 \`cdn_url\` 查不到时，直接按 \`md5\` 在缓存目录尝试这些后缀：

1. \`.gif\`
2. \`.png\`
3. \`.webp\`
4. \`.jpg\`
5. \`.jpeg\`

只要命中其中一个文件，就能直接显示/导出，不需要再走网络下载。

`,jT=`---
id: wechat-legacy-message-taxonomy
title: 扩展消息类型
subtitle: 文本、媒体、系统与扩展消息的统一判型规则
articleRole: sub
parentId: wechat-legacy-parser-main
link: '#'
---
# local_type 与 appmsg 子类型

## 1. 判型原则

1. 第一层用 \`local_type\` 判大类。
2. 第二层对 \`local_type=49\` 或含 \`<appmsg>\` 的内容解析 \`<type>\` 子类型。
3. 特殊大整数 \`local_type\` 直接按固定语义归类。

## 2. 一级类型（local_type）

| local_type | 语义 |
|---|---|
| 1 | 文本 |
| 3 | 图片 |
| 34 | 语音 |
| 42 | 名片 |
| 43 | 视频 |
| 47 | 动画表情 |
| 48 | 位置 |
| 49 | appmsg 容器 |
| 50 | 通话 |
| 10000 | 系统消息 |
| 244813135921 | 引用消息 |
| 266287972401 | 拍一拍 |
| 81604378673 | 聊天记录 |
| 154618822705 | 小程序 |
| 8594229559345 | 红包 |
| 8589934592049 | 转账 |
| 34359738417 | 文件 |
| 103079215153 | 文件 |
| 25769803825 | 文件 |

## 3. 二级类型（appmsg/type）

当消息满足任一条件时进入二级解析：

1. \`local_type == 49\`
2. 内容包含 \`<appmsg>\` 或 HTML 实体版本

推荐子类型映射：

| appmsg/type | 语义 |
|---|---|
| 3 | 音乐 |
| 5 | 链接卡片 |
| 6 | 文件 |
| 19 | 聊天记录转发 |
| 33 | 小程序 |
| 36 | 小程序 |
| 49 | 链接卡片 |
| 57 | 引用回复 |
| 87 | 群公告 |
| 2000 | 转账 |
| 2001 | 红包 |

## 4. 判型流程（推荐）

1. 先看 \`local_type\` 是否命中固定大类。
2. 若 \`local_type\` 为 49 或内容含 appmsg，再读 \`appmsg/type\`。
3. \`appmsg/type\` 有值时覆盖默认 \`49=链接\` 的粗分类。
4. 当所有子类型匹配失败时，回落使用一级类型的默认占位文案。

## 5. 语义文案标准

标准占位文案：

1. 图片：\`[图片]\`
2. 语音：\`[语音消息]\`
3. 视频：\`[视频]\`
4. 位置：\`[位置]\`
5. 系统：\`[系统消息]\`
6. 转账：\`[转账]\`
7. 红包：\`[红包]\`
8. 引用：\`[引用消息]\`

## 6. 统计 SQL

## 6.1 会话内 local_type 分布

\`\`\`sql
SELECT local_type, COUNT(*) AS cnt
FROM message_0
GROUP BY local_type
ORDER BY cnt DESC;
\`\`\`

多分片库可按同结构分别统计后合并。

## 6.2 49 类消息子类型分布

\`\`\`sql
SELECT
  CASE
    WHEN message_content LIKE '%<type>57</type>%' THEN '57'
    WHEN message_content LIKE '%<type>19</type>%' THEN '19'
    WHEN message_content LIKE '%<type>6</type>%'  THEN '6'
    WHEN message_content LIKE '%<type>5</type>%'  THEN '5'
    ELSE 'other'
  END AS appmsg_type,
  COUNT(*) AS cnt
FROM message_0
WHERE local_type = 49
GROUP BY appmsg_type
ORDER BY cnt DESC;
\`\`\`

## 7. 误判高发点

1. 只按 \`local_type=49\` 统一当链接，忽略子类型。
2. 错误使用全局正则提取 \`<type>\`，导致误判嵌套结构体内的同名节点。
3. 位置消息未解析 \`location.label/poiname\`，导致内容不可读。
4. 系统消息未做标签清洗，输出残留 XML。

## 8. 验收标准

1. 统计总量与数据库行数一致。
2. 常见子类型（链接/文件/聊天记录/小程序/引用）均可区分。
3. 大整数 \`local_type\` 不再落入 \`unknown\`。
4. 导出文案不出现大段 XML 原文。
`,qT=`---
id: wechat-key-acquisition-windows
title: 3.1 Windows：数据库密钥挂点定位机制
subtitle: 从字符串引用链到版本特征回退的双通道定位
articleRole: sub
parentId: 03-密钥获取机制总览
link: '#'
---

# Windows：数据库密钥定位

## 1. 路径：\`RemoteScannerCommon::SearchForHookAddress\`

### 1.1 锁定模块与节区

1. 先定位 \`Weixin.dll\`。
2. 读取远程 PE 节区，拿到 \`.rdata\` 和 \`.text\`。

### 1.2 以字符串为锚点

1. 在 \`.rdata\` 中查找字符串：\`com.Tencent.WCDB.Config.Cipher\`。
2. 在 \`.text\` 里找对该字符串的 \`lea rdx, [rip+rel32]\` 引用（opcode \`48 8D 15\`）。

### 1.3 计算中间对象地址（unk）

对第一个命中的 \`lea rdx\`，向前 7 字节检查是否存在：

\`48 8D 0D <rel32>\`（\`lea rcx, [rip+rel32]\`）

若成立，则按 RIP 相对寻址规则计算 \`unk\` 的实际地址。

### 1.4 二次引用追踪到目标函数

1. 再次在 \`.text\` 中查找对 \`unk\` 的 \`lea rdx\` 引用。
2. 从该引用点向后回溯 0x100 字节，查找 \`CC CC CC CC\` 边界。
3. 命中后将 \`head + 4\` 作为最终挂点地址。


### 2. 整体镜像分块扫描

1. 对 \`Weixin.dll\` 做 1MB 分块扫描。
2. 按 \`pattern + mask\` 匹配全部候选。
3. 要求候选数必须等于 1。
4. 最终挂点 = \`match + offset\`。

`,VT=`---
id: wechat-key-acquisition-macos
title: 3.2 macOS：数据库密钥挂点定位机制
subtitle: 基于 ARM64 语义形态的候选收敛与严格校验
articleRole: sub
parentId: 03-密钥获取机制总览
link: '#'
---

# macOS：数据库密钥挂点定位机制

当前采用锚点 + 语义 + 严格校验的定位机制，由于Mac端特性，其无法采用字符串定位

## 1. 模块与范围选择

### 1.1 优先主可执行映射

优先选择主二进制范围（\`/Contents/MacOS/WeChat\`），避免误扫 framework/helper/dylib。

### 1.2 新版本补充策略

当微信版本大于4.1.8的时候，主模块从/Contents/MacOS/WeChat变成了framework中的wechat.dylib，所以需要优先考虑wechat.dylib，旧版本则直接匹配Wechat模块

## 2. 锚点与候选生成

找到锚点字节：

\`mov x3, x2; mov x2, x1\`

对应字节序列：

\`E3 03 02 AA E2 03 01 AA\`

命中锚点后，候选地址定义为：

\`candidate = anchor - 0x10\`

## 3. 候选语义判定

候选要满足严格 ARM64 形态：

1. \`ADRP\`
2. \`LDR (imm64)\`
3. \`CBZ\`
4. \`BR\`
5. \`mov x3, x2\`
6. \`mov x2, x1\`

并且在前 \`0x80\` 字节内必须存在无条件 \`B\` 跳转。

## 4. 严格收敛

通过前面的还不够，必须再验证其分支目标是否命中 DB sink 形态：

1. \`ADRP + LDR + CBZ + BR\`
2. 紧跟 \`cbz x0\`
3. \`cbz x2\`
4. \`cbz w3\`

只有通过这层校验，才能作为最终的选择

## 5. 命中后如何确认是最终数据库密钥

断点命中后不会直接把当前数据当最终结果，而是继续做一次参数过滤：

1. 先确认命中线程 PC 在 \`target\` 或 \`target + 4\`。
2. 读取寄存器参数（arm64 下看 \`x1\`、\`x2\`）。
3. 只接受 \`x1 != 0 && x2 == 32\` 的调用。

其中：

1. \`x1\` 代表 key 指针地址。
2. \`x2\` 代表 key 长度。

只有长度正好 \`32\` 才视为最终数据库密钥调用。  
其他长度（例如 99，这是派生后子密钥的长度，并非主密钥）会被跳过，并重新挂断点继续等待下一次命中。

在参数满足后，才会执行：

1. 从 \`x1\` 指向地址读取 32 字节。
2. 转十六进制字符串输出。

因此 macOS 侧判定标准不是“断点触发就成功”，而是“断点触发 + 参数长度=32 + 可读出32字节”。
`,YT=`---
id: wechat-key-acquisition-linux
title: 3.3 Linux：数据库密钥挂点定位机制
subtitle: ELF 静态扫描定位 targetVA，再映射到进程绝对地址
articleRole: sub
parentId: 03-密钥获取机制总览
link: '#'
---

# Linux：数据库密钥挂点定位机制

## 1. \`db_scan\` 的核心入口

1. 先取 \`微信的pid\`。
2. 用 \`LinuxScanner::SearchForHookAddress("/proc/<pid>/exe", scanRes)\` 找 \`targetVA\`。
3. 再把 \`targetVA\` 转成运行时绝对地址 \`targetAddr\`。

## 2. 静态定位算法

### 2.1 解析 ELF 节区

扫描器先解析目标 ELF 的：

1. \`.rodata\`
2. \`.text\`

### 2.2 字符串锚点

在 \`.rodata\` 查找：

\`com.Tencent.WCDB.Config.Cipher\`

### 2.3 第一跳引用

在 \`.text\` 里找：

\`lea rsi, [rip+disp32]\`（字节 \`48 8D 35\`）

并要求它指向上面的字符串地址。

### 2.4 反推出中间目标（unkVA）

以第一跳命中点为基准，检查其前 7 字节是否是：

\`48 8D 3D <disp32>\`（\`lea rdi, [rip+disp32]\`）

若成立，计算得到 \`unkVA\`。

### 2.5 第二跳引用

继续在 \`.text\` 查找 \`lea rsi\` 指向 \`unkVA\` 的位置。

### 2.6 回溯函数头

从第二跳位置向后回扫最多 \`0x500\` 字节，寻找函数序言：

\`55 41 57\`

命中后该位置即 \`headVA\`，并作为 \`result.targetVA\` 返回。

## 3. 从 \`targetVA\` 到 \`targetAddr\`

\`db_scan\` 不直接返回可 Hook 的绝对地址，而是：

1. 读取 \`/proc/<pid>/maps\` 找主可执行映射基址 \`baseAddr\`。
2. 计算：\`targetAddr = baseAddr + targetVA\`。

最终输出给 \`db_hook\` 的就是这个 \`targetAddr\`。

## 4. \`db_hook\` 如何使用该挂点

\`db_hook\` 阶段调用 \`LinuxHooker::CaptureKey(pid, targetAddr, ...)\`：

1. attach 全线程。
2. 在 DR0 设置硬件断点到 \`targetAddr\`。
3. 命中后检查 \`keyLen == 32\` 并提取 key buffer。

`,QT=`---
id: wechat-image-aes-xor-key-acquisition
title: 3.4 图片 AES/XOR 密钥获取
subtitle: 先取 code，再用 wxid 推导并验真；失败时走内存兜底
articleRole: sub
parentId: 03-密钥获取机制总览
link: '#'
---

# 图片 AES/XOR 密钥获取

\`code\` 来自微信本地缓存目录 \`kvcomm\` 的文件名。

## 1. 你要准备的两个值

1. \`xorKey\`：用于 V3 全文件 XOR，或 V2 的尾段 XOR。
2. \`aesKey\`：用于 V2 的 AES-128-ECB 主段解密。

## 2. \`code\` 到底怎么准备

### 2.1 找到 kvcomm 目录

按系统找：

1. Windows：\`%USERPROFILE%\\AppData\\Roaming\\Tencent\\xwechat\\net\\kvcomm\`
2. macOS（常见）：
\`~/Library/Containers/com.tencent.xinWeChat/Data/Documents/app_data/net/kvcomm\`
3. Linux（常见）：
\`~/.xwechat/net/kvcomm\`

如果你的微信数据目录是自定义的，原则一样：找到 \`net/kvcomm\`。

### 2.2 从文件名提取 \`code\`

在 \`kvcomm\` 下找类似文件：

1. \`key_123456789_xxx.statistic\`（Windows/macOS 常见）
2. \`key_xxx_123456789_xxx\`（Linux 上也常见带额外前缀）

提取规则：

1. 取文件名中的那段十进制数字（\`1 ~ 4294967295\`）。
2. 去重后作为 \`code\` 候选集合。

## 3. 准备 \`wxid\`

准备当前账号 \`wxid\`，然后做归一化：

1. 如果是数据库目录提取的 \`wxid_xxx_yyyy\`，只保留到第二个下划线前：\`wxid_xxx\`。
2. 其他格式保持原值。

## 4. 用 code + wxid 计算 AES/XOR

对每组 \`(code, cleanedWxid)\` 计算：

\`\`\`text
xorKey = code & 0xFF
aesKey = MD5(String(code) + cleanedWxid).substring(0, 16)
\`\`\`

## 5. 验真

推荐用一份 V2 图片样本验真：

1. 从 V2 \`.dat\` 中取 16 字节密文：偏移 \`0x0F..0x1F\`。
2. 用候选 \`aesKey\` 做 AES-128-ECB 解密（无自动填充）。
3. 解密后命中图片头（JPG/PNG/WEBP/WXGF/GIF）才算正确。

命中后，这组 \`aesKey + xorKey\` 才能用于批量解密。

## 6. 如果拿不到 \`code\`，怎么兜底

无 \`code\` 时，依然可以分两步兜底：

1. 从 V2 样本末尾两字节估算 \`xorKey\`：
候选 \`k = x XOR 0xFF\`，并要求 \`k == (y XOR 0xD9)\`。
2. 对微信进程做内存扫描，找可用 \`aesKey\`，再用“样本头验真”确认。

## 7. 三端差异

1. Windows：\`code\` 来源稳定，优先走 \`kvcomm -> 公式 -> 验真\`。
2. macOS：同样先走 \`kvcomm\`；若进程扫描，常需要管理员授权，且受系统安全策略影响。
3. Linux：先本地 \`kvcomm\` 提取；失败再走进程扫描，通常需要更高权限。

## 8. 最短执行清单

1. 找到 \`kvcomm\` 目录并提取全部 \`code\`。
2. 准备并清洗 \`wxid\`。
3. 批量计算 \`xorKey/aesKey\`。
4. 用 V2 样本做 AES 验真。
5. 验真失败再走内存扫描兜底。
`,FT=`---
id: wechat-key-acquisition-main
title: 三、密钥获取机制总览
subtitle: 先区分数据库密钥与图片密钥，再按系统执行获取流程
articleRole: main
link: '#'
---

# 密钥获取机制总览

做微信本地数据解析时，先把“密钥”分成两类：

1. 数据库密钥：用于打开加密数据库（如 \`message_*.db\`）。
2. 图片密钥：用于解密聊天图片 \`.dat\`（\`xorKey + aesKey\`）。

这两类密钥来源不同，不要混用。

## 1. 统一流程

推荐按下面顺序执行：

1. 先拿数据库密钥，确认数据库可正常读取。
2. 再拿图片密钥，优先走 \`kvcomm -> code -> 公式推导 -> 样本验真\`。
3. 若推导失败，再走内存扫描兜底。

## 2. 三端核心差异

1. Windows：自动化程度最高，数据库与图片都可直接走本地流程，失败后可内存兜底。
2. macOS：受系统安全策略影响明显，进程级扫描常需要管理员授权与调试权限。
3. Linux：本地提取较直接，但进程内存扫描通常需要更高权限（常见为 \`sudo\`）。

## 3. 图片密钥的关键点

图片解密不是只要一个值，而是两把钥匙：

1. \`xorKey = code & 0xFF\`
2. \`aesKey = MD5(String(code) + cleanedWxid).substring(0, 16)\`

其中 \`code\` 来自 \`kvcomm\` 文件名，\`wxid\` 需要按规则清洗（如 \`wxid_xxx_yyyy -> wxid_xxx\`）。

## 4. 为什么必须验真

密钥计算后要做样本验真，否则非常容易“算出一组错密钥还以为成功”。

验真方式：

1. 取一份 V2 图片样本的 \`0x0F..0x1F\` 16 字节密文。
2. 用候选 \`aesKey\` 做 AES-128-ECB 解密。
3. 命中 JPG/PNG/WEBP/WXGF/GIF 头才算通过。

## 5. 常见失败原因

1. 用错账号目录，导致 \`wxid\` 不匹配。
2. \`kvcomm\` 没有有效 \`code\` 文件（缓存过少或目录选错）。
3. \`wxid\` 没做清洗，AES 计算错误。
4. 把 V1/V2/V3 混为一种算法。
5. 无验真直接批量解密，结果全部损坏。

## 6. 阅读顺序

1. 先读各系统文章（\`03-01/03-02/03-03\`）确定你的平台操作步骤。
2. 再读 \`03-04\`，按用户流程拿到可用 \`xorKey/aesKey\`。
`,ZT=`---
id: 98-contact-support
title: "联系与支持"
subtitle: "与我们交流，支持项目发展"
articleRole: attachment
link: '#'
---

## 联系我们

如果你在使用过程中遇到问题，或者有任何建议和想法，欢迎通过以下方式联系我们：

- **GitHub Issues**: [https://github.com/hicccc77/WeFlow/issues](https://github.com/hicccc77/WeFlow/issues)
- **项目主页**: [https://github.com/hicccc77/WeFlow](https://github.com/hicccc77/WeFlow)
- **邮箱**: yccccccy@proton.me

## 支持我们

如果这个项目对你有帮助，欢迎通过以下方式支持我们：

### 爱发电
[https://afdian.com/a/weflow](https://afdian.com/a/weflow)

### 特殊渠道

**波场 USDT (TRC20)**
\`\`\`
TFVd9UyorVM4wVpZTjJLEp3sMGTqieRLYu
\`\`\`

**以太坊 USDT (ERC20)**
\`\`\`
0x121447f4A098efA323eF5098eF81c62216bF6730
\`\`\`

你的支持是我们持续维护和改进项目的动力。感谢每一位支持者！
`,KT=`---
id: 99-acknowledgments
title: "致谢"
subtitle: "致敬那些曾为这片荒原点亮过火把的人"
articleRole: attachment
---

本项目的诞生，是一场在封闭生态里缓慢前行的数字考古。这趟旅程绝非一人之功，它离不开开源社区的无私奉献，以及每一位同路人的鼎力支持。在此，向所有在这片荒原上点亮过火把的先驱与伙伴，致以最诚挚的敬意

## 核心贡献者

在这条充满未知与壁垒的逆向之路上，特别感谢本项目的两位核心贡献者：

* **[@JiQingzhe2004](https://github.com/JiQingzhe2004)**
* **[@xunchahaha](https://github.com/xunchahaha)**

## 技术致谢

以下开源项目为 WeFlow 与 [Echotrace](https://github.com/ycccccccy/echotrace) 的研发提供了至关重要的基石与灵感：

* **[密语 CipherTalk](https://github.com/ILoveBingLu/miyu)**：为项目起步阶段提供了不可或缺的核心基础框架
* **[WeChat-Channels-Video-File-Decryption](https://github.com/Evil0ctal/WeChat-Channels-Video-File-Decryption)**：为朋友圈视频的解密提供了重要的技术参考
* **[WxDatDecrypt](https://github.com/recarto404/WxDatDecrypt)**：为微信图片 DAT 文件的解密算法提供了宝贵的实现范例
* **[@H3CoF6](https://github.com/H3CoF6)**：为项目提供了Linux平台的密钥与功能适配支持
* **致敬曾经的先驱项目**：感谢曾在开源社区活跃、贡献过相关解析逻辑的所有开发者。哪怕你们的代码已经失效，项目已被迫关闭，但那些早期的探索路径，依然为我们提供了宝贵的经验

## 社区贡献者鸣谢

感谢每一位参与完善 [Echotrace](https://github.com/ycccccccy/echotrace) 和 **[WeFlow](https://github.com/hicccc77/WeFlow)** 的匿名贡献者、测试者与提出 Issue 的朋友。是你们一次次的反馈与修补，让这条找回记忆的小径变得更加平坦

## 最后的最后

感谢每一个珍视回忆的用户。你们对过往点滴的执着，赋予了这些枯燥代码最鲜活、最生动的意义`,JT=["main","sub","attachment"],WT=Object.assign({"../content/articles/00-一切的起点.md":AT,"../content/articles/01-01-Message表细节.md":zT,"../content/articles/01-02-Session表细节.md":RT,"../content/articles/01-03-Contact表细节.md":wT,"../content/articles/01-04-Sns朋友圈表细节.md":CT,"../content/articles/01-05-FTS消息搜索表细节.md":NT,"../content/articles/01-06-表情表细节.md":DT,"../content/articles/01-07-多媒体表细节.md":OT,"../content/articles/01-08-硬链接表细节.md":MT,"../content/articles/01-09-头像表细节.md":LT,"../content/articles/01-微信文件存储分析.md":UT,"../content/articles/02-01-图片DAT文件解密算法.md":BT,"../content/articles/02-02-朋友圈解析机制.md":GT,"../content/articles/02-03-朋友圈媒体下载.md":IT,"../content/articles/02-04-语音解密机制.md":XT,"../content/articles/02-05-商店表情解析与无URL处理机制.md":HT,"../content/articles/02-核心解析机制.md":jT,"../content/articles/03-01-Windows密钥获取实现.md":qT,"../content/articles/03-02-macOS密钥获取实现.md":VT,"../content/articles/03-03-Linux密钥获取实现.md":YT,"../content/articles/03-04-图片AES与XOR密钥获取机制.md":QT,"../content/articles/03-密钥获取机制总览.md":FT,"../content/articles/98-联系与支持.md":ZT,"../content/articles/99-致谢与鸣谢.md":KT}),$T={"00-一切的起点":{articleRole:"main"},"01-微信文件存储分析":{articleRole:"main"},"01-01-Message表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-02-Session表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-03-Contact表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-04-Sns朋友圈表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-05-FTS消息搜索表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-06-表情表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-07-多媒体表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-08-硬链接表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"01-09-头像表细节":{articleRole:"sub",parentId:"01-微信文件存储分析"},"02-核心解析机制":{articleRole:"main"},"02-01-图片DAT文件解密算法":{articleRole:"sub",parentId:"02-核心解析机制"},"02-02-朋友圈解析机制":{articleRole:"sub",parentId:"02-核心解析机制"},"02-03-朋友圈媒体下载":{articleRole:"sub",parentId:"02-核心解析机制"},"02-04-语音解密机制":{articleRole:"sub",parentId:"02-核心解析机制"},"02-05-商店表情解析与无URL处理机制":{articleRole:"sub",parentId:"02-核心解析机制"},"03-密钥获取机制总览":{articleRole:"main"},"03-01-Windows密钥获取实现":{articleRole:"sub",parentId:"03-密钥获取机制总览"},"03-02-macOS密钥获取实现":{articleRole:"sub",parentId:"03-密钥获取机制总览"},"03-03-Linux密钥获取实现":{articleRole:"sub",parentId:"03-密钥获取机制总览"},"03-04-图片AES与XOR密钥获取机制":{articleRole:"sub",parentId:"03-密钥获取机制总览"}},Tp=l=>{const u=l.trim();return u.startsWith('"')&&u.endsWith('"')||u.startsWith("'")&&u.endsWith("'")?u.slice(1,-1):u},PT=l=>{const u=l.match(/^---\r?\n([\s\S]*?)\r?\n---\r?\n?/);if(!u)return{frontmatter:{},body:l.trim()};const a=u[1],r=l.slice(u[0].length).trim(),c={};let m=null;for(const f of a.split(/\r?\n/)){const h=f.match(/^\s*-\s*(.+)\s*$/);if(h&&m){const E=c[m];Array.isArray(E)&&E.push(Tp(h[1]));continue}const p=f.match(/^([A-Za-z0-9_]+):\s*(.*)$/);if(!p){m=null;continue}const[,d,_]=p,y=_.trim();if(y===""){c[d]=[],m=d;continue}c[d]=Tp(y),m=null}return{frontmatter:c,body:r}},gi=(l,u,a="")=>{const r=l[u];return typeof r=="string"?r.trim():a},nS=l=>JT.find(u=>u===l)??"main",eS=l=>{var u;return((u=l.split("/").pop())==null?void 0:u.replace(/\.md$/,""))??"untitled-report"},tS=Object.entries(WT).map(([l,u])=>{const{frontmatter:a,body:r}=PT(u),c=eS(l),m=$T[c]||{},f=m.title??gi(a,"title",c),h=gi(a,"articleRole","main"),p=m.articleRole??nS(h),d=gi(a,"parentId",""),_=m.parentId??(d||void 0);return{id:c,title:f,subtitle:gi(a,"subtitle",""),summary:gi(a,"summary")||void 0,contentMarkdown:r||`# ${f}

暂无正文内容。`,link:gi(a,"link")||void 0,articleRole:p,parentId:p==="sub"?_:void 0}}),xa=tS,_i=l=>l==null||typeof l=="boolean"?"":typeof l=="string"||typeof l=="number"?String(l):Array.isArray(l)?l.map(_i).join(""):he.isValidElement(l)?_i(l.props.children):"",Ta=l=>l.toLowerCase().trim().replace(/[`~!@#$%^&*()_=+[{\]}|\\;:'",.<>/?，。！？、（）【】《》]/g,"").replace(/\s+/g,"-")||"section",lS=l=>{const u=l.split(`
`),a=[];let r=!1;for(const c of u){const m=c.trim();if(m.startsWith("```")){r=!r;continue}if(r)continue;const f=/^(#{1,3})\s+(.+)$/.exec(m);f&&a.push({level:f[1].length,text:f[2].trim(),id:Ta(f[2].trim())})}return a},Sp=l=>l.some(u=>typeof u=="string"?u.trim().length>0:typeof u=="number"?!0:u!=null),kp=l=>{const u=he.Children.toArray(l),a=[[]],r=()=>{const m=a[a.length-1];Sp(m)&&a.push([])};for(const m of u){if(typeof m=="string"||typeof m=="number"){const f=String(m).split(/([；;])/);for(const h of f){if(h==="；"||h===";"){r();continue}h.length!==0&&a[a.length-1].push(h)}continue}a[a.length-1].push(m)}const c=a.filter(Sp);return c.length<=1?l:c.map((m,f)=>J.jsx("span",{className:"table-cell-line",children:m},`cell-line-${f}`))};function iS(){var B;const[l,u]=he.useState(""),[a,r]=he.useState(((B=xa[0])==null?void 0:B.id)??""),[c,m]=he.useState(!1),[f,h]=he.useState(0),[p,d]=he.useState(""),_=he.useRef(null);he.useEffect(()=>{const D=()=>{const K=window.innerHeight*.8;m(window.scrollY>K);const tn=document.documentElement.scrollTop,w=document.documentElement.scrollHeight-document.documentElement.clientHeight;w>0&&h(tn/w*100)};return window.addEventListener("scroll",D,{passive:!0}),D(),()=>window.removeEventListener("scroll",D)},[]);const y=he.useMemo(()=>{const D=xa.filter(un=>un.articleRole==="main"||!un.parentId),K=new Set(D.map(un=>un.id)),tn=new Map,w=[];for(const un of xa)if(un.articleRole==="sub")if(un.parentId&&K.has(un.parentId)){const ln=tn.get(un.parentId)??[];ln.push(un),tn.set(un.parentId,ln)}else w.push(un);const nn=D.map(un=>({main:un,children:tn.get(un.id)??[]})),P=[];for(const un of nn){P.push(un.main);for(const ln of un.children)P.push(ln)}for(const un of w)P.push(un);return{branches:nn,orphanSubs:w,flatSequence:P}},[]),E=he.useMemo(()=>xa.find(D=>D.id===a)||y.flatSequence[0],[a,y.flatSequence]),b=he.useMemo(()=>{const D=y.flatSequence.findIndex(K=>K.id===a);return D!==-1&&D<y.flatSequence.length-1?y.flatSequence[D+1]:null},[a,y.flatSequence]),z=he.useMemo(()=>{const D=l.trim().toLowerCase();return D?y.flatSequence.filter(K=>K.title.toLowerCase().includes(D)||K.subtitle.toLowerCase().includes(D)):y.flatSequence},[l,y.flatSequence]),I=(E==null?void 0:E.contentMarkdown)??"# 暂无可渲染内容",Y=he.useMemo(()=>lS(I),[I]);he.useEffect(()=>{if(Y.length===0)return;const D=setTimeout(()=>{const K=new IntersectionObserver(tn=>{tn.forEach(w=>{w.isIntersecting&&d(w.target.id)})},{rootMargin:"-100px 0px -60% 0px"});return Y.forEach(tn=>{const w=document.getElementById(tn.id);w&&K.observe(w)}),()=>K.disconnect()},100);return()=>clearTimeout(D)},[Y,a]);const O=()=>{if(_.current){const D=_.current.getBoundingClientRect().top+window.scrollY-40;window.scrollTo({top:D,behavior:"smooth"})}},F=(D,K)=>{D.preventDefault();const tn=document.getElementById(K);if(!tn)return;const w=tn.getBoundingClientRect().top+window.scrollY-80;window.scrollTo({top:w,behavior:"smooth"})},q=(D,K=!0)=>{if(r(D),u(""),K&&_.current){const tn=_.current.getBoundingClientRect().top+window.scrollY-40;window.scrollTo({top:tn,behavior:"smooth"})}},on=D=>{D.key==="Enter"&&z.length>0&&q(z[0].id)},mn={h1:({children:D,...K})=>J.jsx("h1",{id:Ta(_i(D)),...K,children:D}),h2:({children:D,...K})=>J.jsx("h2",{id:Ta(_i(D)),...K,children:D}),h3:({children:D,...K})=>J.jsx("h3",{id:Ta(_i(D)),...K,children:D}),h4:({children:D,...K})=>J.jsx("h4",{id:Ta(_i(D)),...K,children:D}),pre:({children:D,...K})=>J.jsx("pre",{className:"mcode-block",...K,children:D}),code:({className:D,children:K,...tn})=>{const w=String(K).replace(/\n$/,"");return!!D||w.includes(`
`)?J.jsx("code",{className:D,...tn,children:w}):J.jsx("code",{className:"mcode-inline",...tn,children:w})},a:({href:D,children:K,onClick:tn,...w})=>{const nn=typeof D=="string"?D:"";if(nn.startsWith("#")){const P=nn.slice(1);return J.jsx("a",{href:nn,...w,onClick:un=>{typeof tn=="function"&&tn(un),F(un,P)},children:K})}return J.jsx("a",{href:D,target:"_blank",rel:"noreferrer",onClick:tn,...w,children:K})},td:({children:D,className:K,...tn})=>J.jsx("td",{className:K,...tn,children:kp(D)}),th:({children:D,className:K,...tn})=>J.jsx("th",{className:K,...tn,children:kp(D)})};return J.jsxs("div",{className:"app-container",children:[J.jsx("div",{className:"reading-progress-bar",style:{width:`${f}%`}}),J.jsx("div",{className:"ambient-bg shape-a"}),J.jsx("div",{className:"ambient-bg shape-b"}),J.jsx("div",{className:"ambient-bg shape-c"}),J.jsx("section",{className:"hero-section",children:J.jsxs("div",{className:"hero-content",children:[J.jsxs("div",{className:"hero-intro",children:[J.jsx("span",{className:"hero-badge",children:"Deep Research Archive"}),J.jsx("h1",{className:"hero-title",children:"微信相关技术研究"}),J.jsxs("p",{className:"hero-desc",children:["在这里，我们记录了这几个月来对于微信的技术研究和探索",J.jsx("br",{}),"这些内容大多是从零开始的摸索，难免有不成熟的地方，也希望能对同样对微信技术感兴趣的朋友有所帮助和启发"]})]}),J.jsxs("div",{className:"hero-interaction",children:[J.jsxs("div",{className:"search-box glass-panel",children:[J.jsxs("svg",{className:"search-icon",width:"20",height:"20",viewBox:"0 0 24 24",fill:"none",stroke:"currentColor",strokeWidth:"2",strokeLinecap:"round",strokeLinejoin:"round",children:[J.jsx("circle",{cx:"11",cy:"11",r:"8"}),J.jsx("path",{d:"m21 21-4.3-4.3"})]}),J.jsx("input",{type:"text",placeholder:"搜索关键词",value:l,onChange:D=>u(D.target.value),onKeyDown:on})]}),l.trim().length>0&&J.jsx("div",{className:"search-results glass-panel",children:z.length===0?J.jsx("p",{className:"no-result",children:"无匹配结果"}):z.slice(0,5).map(D=>J.jsx("button",{className:"search-result-item",onClick:()=>q(D.id),children:J.jsx("span",{className:"res-title",children:D.title})},D.id))}),!l.trim()&&J.jsxs("div",{className:"scroll-hint",onClick:O,children:[J.jsx("div",{className:"mouse-icon",children:J.jsx("div",{className:"wheel"})}),J.jsx("span",{children:"下滑或搜索开始探索"})]})]})]})}),J.jsxs("section",{className:"article-section",id:"article-main",ref:_,children:[J.jsxs("aside",{className:`sidebar-index glass-panel ${c?"visible":""}`,children:[J.jsxs("div",{className:"sidebar-header",children:[J.jsx("h3",{children:"探索目录"}),J.jsxs("p",{children:[xa.length," 篇研究"]})]}),J.jsxs("div",{className:"sidebar-list",children:[y.branches.map(D=>J.jsxs("div",{className:"tree-group",children:[J.jsxs("button",{className:`index-item main-item ${D.main.id===a?"active":""}`,onClick:()=>q(D.main.id,!0),title:D.main.title,children:[J.jsx("span",{className:"item-title",children:D.main.title}),D.main.id===a&&J.jsx("div",{className:"item-indicator"})]}),D.children.length>0&&J.jsxs("div",{className:"tree-children",children:[J.jsx("div",{className:"tree-line"}),D.children.map(K=>J.jsxs("button",{className:`index-item sub-item ${K.id===a?"active":""}`,onClick:()=>q(K.id,!0),title:K.title,children:[J.jsx("span",{className:"sub-dash",children:"-"}),J.jsx("span",{className:"item-title",children:K.title}),K.id===a&&J.jsx("div",{className:"item-indicator"})]},K.id))]})]},D.main.id)),y.orphanSubs.length>0&&J.jsxs("div",{className:"tree-group orphan-group",children:[J.jsx("div",{className:"orphan-title",children:"未分类附录"}),y.orphanSubs.map(D=>J.jsxs("button",{className:`index-item sub-item ${D.id===a?"active":""}`,onClick:()=>q(D.id,!0),title:D.title,children:[J.jsx("span",{className:"item-title",children:D.title}),D.id===a&&J.jsx("div",{className:"item-indicator"})]},D.id))]})]})]}),J.jsxs("div",{className:"article-canvas glass-panel",children:[J.jsxs("article",{className:"markdown-body",children:[J.jsxs("header",{className:"article-header",children:[J.jsx("h1",{className:"main-report-title",children:E==null?void 0:E.title}),J.jsx("p",{className:"main-report-subtitle",children:E==null?void 0:E.subtitle})]},`head-${a}`),J.jsx("div",{className:"article-content",children:J.jsx(mE,{remarkPlugins:[kT],components:mn,children:I})},`content-${a}`)]}),b?J.jsxs("div",{className:"next-article-nav",onClick:()=>q(b.id,!0),children:[J.jsxs("div",{className:"next-content",children:[J.jsx("div",{className:"next-label",children:"下一篇"}),J.jsx("div",{className:"next-title",children:b.title})]}),J.jsx("div",{className:"next-arrow",children:J.jsxs("svg",{width:"24",height:"24",viewBox:"0 0 24 24",fill:"none",stroke:"currentColor",strokeWidth:"2.5",strokeLinecap:"round",strokeLinejoin:"round",children:[J.jsx("path",{d:"M5 12h14"}),J.jsx("path",{d:"m12 5 7 7-7 7"})]})})]}):J.jsx("div",{className:"end-of-archive",children:"—— 你已经抵达了这段旅程的尽头，剩下的路，要你自己走下去了 ——"})]}),Y.length>0&&J.jsxs("aside",{className:`sidebar-toc glass-panel ${c?"visible":""}`,children:[J.jsx("h4",{className:"toc-title",children:"当前章节"}),J.jsx("div",{className:"toc-list",children:Y.map((D,K)=>J.jsx("a",{href:`#${D.id}`,className:`toc-link level-${D.level} ${p===D.id?"active-heading":""}`,onClick:tn=>F(tn,D.id),children:D.text},`${D.id}-${K}`))})]})]})]})}e1.createRoot(document.getElementById("root")).render(J.jsx(F_.StrictMode,{children:J.jsx(iS,{})}));
