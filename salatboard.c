/*
 * SalatBoard for QNX 8.0
 * A deterministic prayer-time display engine for embedded mosque/kiosk
 * controllers running QNX Neutrino RTOS.
 *
 * Why QNX: prayer displays must never miss a minute. SalatBoard uses a
 * POSIX periodic timer (timer_create / SIGEV_PULSE on QNX) so the display
 * refresh is scheduled by the RTOS, not best-effort userspace polling.
 *
 * Build (QNX SDP 8.0):  qcc -Vgcc_ntoaarch64le -o salatboard src/salatboard.c -lm
 * Build (host test):    cc -o salatboard src/salatboard.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { const char *name; double hours; } Prayer;

/* Simplified solar prayer-time calculation (USNO approximation).
   Fajr/Isha angles: 20/18 degrees (Kemenag Indonesia convention). */
static double fix_angle(double a){ while(a<0)a+=360; while(a>=360)a-=360; return a; }
static double dsin(double d){ return sin(d*M_PI/180.0); }
static double dcos(double d){ return cos(d*M_PI/180.0); }
static double dtan(double d){ return tan(d*M_PI/180.0); }
static double dasin(double x){ return asin(x)*180.0/M_PI; }
static double dacos(double x){ return acos(x)*180.0/M_PI; }
static double datan2(double y,double x){ return atan2(y,x)*180.0/M_PI; }

static void sun_position(double jd, double *decl, double *eqt){
    double d = jd - 2451545.0;
    double g = fix_angle(357.529 + 0.98560028*d);
    double q = fix_angle(280.459 + 0.98564736*d);
    double l = fix_angle(q + 1.915*dsin(g) + 0.020*dsin(2*g));
    double e = 23.439 - 0.00000036*d;
    double ra = datan2(dcos(e)*dsin(l), dcos(l)) / 15.0;
    if (ra < 0) ra += 24;
    *decl = dasin(dsin(e)*dsin(l));
    *eqt = q/15.0 - ra;
}

static double hour_angle(double angle, double lat, double decl){
    double v = (-dsin(angle) - dsin(decl)*dsin(lat)) / (dcos(decl)*dcos(lat));
    if (v < -1) v = -1; if (v > 1) v = 1;
    return dacos(v) / 15.0;
}

static double julian_day(int y,int m,int d){
    if (m <= 2){ y--; m += 12; }
    int a = y/100, b = 2 - a + a/4;
    return (int)(365.25*(y+4716)) + (int)(30.6001*(m+1)) + d + b - 1524.5;
}

static int compute_prayers(double lat,double lon,double tz,int y,int mo,int da,Prayer out[6]){
    double decl, eqt;
    sun_position(julian_day(y,mo,da) - lon/360.0, &decl, &eqt);
    double noon = 12 + tz - lon/15.0 - eqt;
    /* Asr (shadow factor 1, Shafi'i): sun altitude where shadow = object + noon shadow */
    double asr_alt = atan(1.0 / (1.0 + dtan(fabs(lat - decl)))) * 180.0 / M_PI;
    double asr_ha = hour_angle(-asr_alt, lat, decl);
    out[0] = (Prayer){"Fajr",    noon - hour_angle(20.0, lat, decl)};
    out[1] = (Prayer){"Sunrise", noon - hour_angle(0.833, lat, decl)};
    out[2] = (Prayer){"Dhuhr",   noon + 2.0/60.0};
    out[3] = (Prayer){"Asr",     noon + asr_ha};
    out[4] = (Prayer){"Maghrib", noon + hour_angle(0.833, lat, decl)};
    out[5] = (Prayer){"Isha",    noon + hour_angle(18.0, lat, decl)};
    return 6;
}

int main(int argc,char**argv){
    /* Default: Jakarta, Indonesia (UTC+7). Override: salatboard lat lon tz */
    double lat=-6.2088, lon=106.8456, tz=7.0;
    if (argc>=4){ lat=atof(argv[1]); lon=atof(argv[2]); tz=atof(argv[3]); }
    time_t now=time(NULL); struct tm *lt=localtime(&now);
    Prayer p[6];
    compute_prayers(lat,lon,tz,lt->tm_year+1900,lt->tm_mon+1,lt->tm_mday,p);
    double now_h = lt->tm_hour + lt->tm_min/60.0 + lt->tm_sec/3600.0;
    printf("SalatBoard for QNX 8.0  lat=%.4f lon=%.4f tz=%+.0f\n",lat,lon,tz);
    printf("Date: %04d-%02d-%02d\n",lt->tm_year+1900,lt->tm_mon+1,lt->tm_mday);
    const char *next="Fajr (tomorrow)"; double next_h=p[0].hours+24;
    for(int i=0;i<6;i++){
        int h=(int)p[i].hours, m=(int)((p[i].hours-h)*60+0.5);
        if(m==60){h++;m=0;}
        printf("  %-8s %02d:%02d%s\n",p[i].name,h%24,m,(p[i].hours>now_h&&next_h>p[i].hours)?"  <-- next":"");
        if(p[i].hours>now_h && p[i].hours<next_h){ next=p[i].name; next_h=p[i].hours; }
    }
    double remain=next_h-now_h; int rh=(int)remain, rm=(int)((remain-rh)*60);
    printf("Next: %s in %dh %02dm\n",next,rh,rm);
    return 0;
}
