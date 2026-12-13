#include <stdio.h>
#include <stdlib.h>
typedef long long ll;
ll jos(ll n, ll k){ if(n==1) return 0; if(k==1) return n-1; if(k>n) return (jos(n-1,k)+k)%n; ll c=n/k; ll r=jos(n-c,k); r-=n%k; if(r<0) r+=n; else r+=r/(k-1); return r; }
int main(int a,char**v){ ll n=atoll(v[1]),k=atoll(v[2]); if(a>3){ ll r=0; for(ll i=2;i<=n;i++) r=(r+k)%i; printf("%lld\n",r+1);} else printf("%lld\n",jos(n,k)+1); }
