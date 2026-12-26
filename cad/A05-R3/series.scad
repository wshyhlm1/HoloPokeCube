// HoloCube A05-R3 • A • white 170-point breadboard. Units mm, front +Y, screen up.
// Prototype dimensions from photos EXCEPT the confirmed 30 mm cube.
// Part names below are also consumed by tools/a05r3_export.mjs.
PART="assembly"; // top_shell | bottom_cover | lcd_clip | duct | fit_frame | assembly
SECTION_CUT=false;
$fn=48;
P=30; SIDE_GAP=0.30; SEAT=3.2; LIP=1.0;
W=70; D=70; H=74; WALL=2; R=8; FLOOR=4.5; SPLIT=27;
IW=W-2*WALL; ID=D-2*WALL;
SCREEN_W=32.4; SCREEN_L=44; PCB=1.6; GLASS=2.1; ACTIVE=27.72; // illustrative lit square, confirm under power
WIDE=false; // optional corner seats for a nearly 30 mm lit square
REAR_TO_CENTER=23;  // estimated from front photo, with longitudinal adjustment
PIN_OFFSET=2.3; PIN_DROP=22.5; SCREEN_GAP=0.40;
BB_W=35; // maximum body used for clearance; flanges modelled separately
C3_REL=-1.27; // back view, left of the centre of the white board
BB_X=-C3_REL; BB_L=46; BB_T=8.5; BB_SETBACK=1.1;
USB_X=BB_X+C3_REL; USB_CENTER=14.2; USB_W=18; USB_H=10.8; // estimated centre, reading 15.2 above centre
TAB_W=7; TAB_OUT=3; TAB_H=7; // clearance envelopes, not measured tabs
THROAT=14.4; RECESS=3.7;
MIC_FACE=13; STACK_TOP=60; // measured from underside of breadboard, includes display

MIC_D=14.2; MIC_FROM_FRONT=4.8; 
IMU_W=20.5; IMU_L=15.6; IMU_X=15.5; IMU_Y=23.6; IMU_PAD=3;
APERTURE=WIDE?30.2:29; OPEN=P+2*SIDE_GAP;
ROOF=H-SEAT-LIP; LCD_Z=ROOF-SCREEN_GAP-GLASS-PCB;
PIN_Y=SCREEN_L-REAR_TO_CENTER-PIN_OFFSET;
BB_Y0=-ID/2+BB_SETBACK; BB_Y1=BB_Y0+BB_L; BB_Z=FLOOR+BB_T;
REAR_END=BB_Y0-RECESS;
USB_Z=FLOOR+USB_CENTER; MIC_Y=BB_Y1-MIC_FROM_FRONT;
MIC_Z=FLOOR+MIC_FACE; AIR_Z=MIC_Z+2.9;
POST_X=IW/2-3.4; POST_Y=ID/2-3.4;
CLIP_X=SCREEN_W/2+3.6; CLIP_Y=9; CLIP_Z=LCD_Z-0.35;
assert(H-SEAT-LIP-SCREEN_GAP-FLOOR>=STACK_TOP+3);
assert(RECESS>=TAB_OUT+.5 && THROAT>TAB_W+.8);
assert(WIDE || (P-APERTURE)/2>=0.5,"Insufficient bearing area");
assert(PIN_Y-1.5>BB_Y1,"Move breadboard rearwards");
assert(LCD_Z-PIN_DROP>AIR_Z+2.4,"Raise cap or lower duct");
assert(IMU_X-IMU_W/2-1.6>3.3,"IMU vs sound channel");
assert(IMU_Y-IMU_L/2>BB_Y1+1,"IMU vs breadboard");
assert(IMU_Y+IMU_L/2+1.55<ID/2,"IMU vs front");
assert(USB_Z+USB_H/2<SPLIT-2,"USB vs seam");
assert(POST_X-3.1>BB_W/2 && LCD_Z>BB_Z+19,"Harness space");
assert(POST_X-3.1>IMU_X+IMU_W/2+.5,"IMU vs front screw boss");
assert(BB_Y1+1.5<IMU_Y-IMU_L/2,"Breadboard stop vs IMU");
assert(MIC_Z+0.35<AIR_Z-2.4,"Mic under duct");
assert(BB_Y0+24<MIC_Y-MIC_D/2,"Mic vs C3");
assert(SCREEN_W/2+6.7<IW/2 && REAR_TO_CENTER<ID/2-1.7,"Display mount");

module rr(w,d,r){offset(r=r)square([w-2*r,d-2*r],center=true);}
module slab(w,d,z,h,r){translate([0,0,z])linear_extrude(h)rr(w,d,r);}
module block(x,y,z,w,d,h){translate([x-w/2,y-d/2,z])cube([w,d,h]);}
module bore(y,z,d,len){translate([0,y,z])rotate([90,0,0])cylinder(d=d,h=len,center=true);}
module opening(){
    translate([0,0,H-SEAT])linear_extrude(SEAT+1)rr(OPEN,OPEN,.45);
    // Gentle entry flare and a straight light stop below it.
    hull(){
        slab(OPEN,OPEN,H-.55,.02,.45);
        slab(OPEN+1.2,OPEN+1.2,H+.02,.02,1.05);
    }
    if(WIDE)intersection(){
        block(0,0,ROOF-1,APERTURE,APERTURE,SEAT+LIP+2);
        rotate([0,0,45])block(0,0,ROOF-1,28*sqrt(2),28*sqrt(2),SEAT+LIP+2);
    } else block(0,0,ROOF-1,APERTURE,APERTURE,SEAT+LIP+2);
}
module fit_frame(){
    // Exact optical interface, small enough for a cheap fit check.
    difference(){slab(38,38,ROOF,H-ROOF,2.4);opening();}
}
// A only. The centre button is split with the housing, not a push switch.
FIT=.30; AF=4.34; NUT_T=2.0; PITCH=59.2;
assert(abs(PITCH-POST_X*2)<.01 && FIT>=.15 && FIT<.51);
module badge(){
    hull(){bore(34.85,SPLIT,22,.45);bore(36.18,SPLIT,21,.34);}
    difference(){bore(36.36,SPLIT,19,.62);bore(36.36,SPLIT,17,2);}
    hull(){bore(36.35,SPLIT,10.3,.3);bore(37.3,SPLIT,9.1,.32);}
}
module case_skin(lower=false){
    difference(){
        union(){
            hull(){
                slab(70,70,4,H-10,8);
                slab(69,69,2.5,H-6,7.5);
                slab(66,66,1.6,H-3,6);
                slab(60,60,1.6,H-1.6,4);
            }
            // R3: widen bottom foot (65/R5.5 -> 68/R6) with a smooth ramp into the flank;
            // keeps z=0 flat, screw positions unchanged, and top shell identical to R2.
            if(lower){
                slab(68,68,0,1.02,6);
                hull(){
                    slab(68,68,1.0,.02,6);
                    slab(69,69,2.5,.02,7.5);
                    slab(70,70,4.0,.05,8);
                }
            } else slab(65,65,0,3,5.5);
            // Raised belt, with a shallow bevel on either edge.
            hull(){slab(69.9,69.9,SPLIT-3.6,7.2,7.95);slab(71.2,71.2,SPLIT-3,6,8.6);}
            badge();
            if(lower) translate([0,-34,0])slab(25,7,3.5,SPLIT-3.4,2);
        }
        slab(IW,ID,FLOOR,H-FLOOR-SEAT-LIP,R-WALL);
        opening();
        // Inset ring and cardinal ticks around the prism.
        difference(){
            translate([0,0,H-.5])cylinder(r=25,h=1,$fn=120);
            translate([0,0,H-.6])cylinder(r=24,h=1.4,$fn=120);
        }
        for(a=[0:90:270])rotate([0,0,a])block(0,26.6,H-.5,1.8,2.1,1);
        bore(37,AIR_Z,2.8,13);
        translate([0,-39,USB_Z])rotate([90,0,0])linear_extrude(23,center=true)rr(USB_W,USB_H,1.9);
        // Rear exhaust slots, low inlet via cable clearance.
        for(s=[-1,1])hull()for(x=[5,15])translate([x*s,0,0])bore(-34,H-12,1.8,9);
    }
}
module posts(z,h){
    for(s=[-1,1],k=[-1,1]){
        translate([s*POST_X,k*POST_Y,z]){
            cylinder(d=6.2,h=h);
            if(z==SPLIT)translate([0,0,1])cylinder(d=7.6,h=h-1);
            // Radial web. Material stays inside the filleted / cylindrical perimeter.
            rotate([0,0,atan2(k,s)])block(1.55,0,0,3.3,3.4,h);
        }
    }
}
module nut_slot(s,k){
    translate([s*POST_X,k*POST_Y,SPLIT]){
        translate([0,0,-.25])cylinder(d=2.5,h=7.75);
        rotate([0,0,atan2(-k,-s)]){
            translate([0,0,2.3])cylinder(d=2*AF/sqrt(3),h=NUT_T,$fn=6);
            block(4,0,2.3,8,AF,NUT_T);
        }
    }
}
// Landing pads with four separate tongues avoid a friction fit along the entire seam.
// The longer tongue cannot enter any of the other three sockets.
module registration(what){
    span=33.6;
    for(i=[0:3])rotate([0,0,i*90]){
        // Offset the front tab for vertical duct insertion and the rear one for the USB.
        len=i==0?16:i==3?5:10; center=31.25; off=i==1?14:i==3?-22.3:0;
        if(what==0||what==1)intersection(){
            block((29.4+span)/2,off,what==0?24.1:SPLIT,span-29.4,len+3.0,what==0?2.9:4);
            
        }
        if(what==0)hull(){
            block(center,off,26.9,1.6,len,2.15);
            block(center,off,29.45,1.0,len-.6,.05);
        }
        if(what==2)block(center,off,26.95,1.6+2*FIT,len+2*FIT,2.95);
    }
}
module clips(){
    for(s=[-1,1])translate([s*CLIP_X,0,CLIP_Z])scale([s,1,1])lcd_clip();
}
module lcd_clip(){
    // Two identical hold-down rails. Insulating tape on the PCB side.
    difference(){
        translate([-1.15,0,0])slab(8.2,24,-1.9,1.9,1.25);
        for(k=[-1,1])translate([0,k*CLIP_Y,-2.5])cylinder(d=2.4,h=4);
    }
}
module top_shell(){
    difference(){
        union(){
            intersection(){case_skin();block(0,0,SPLIT,108,108,H-SPLIT+1);}
            // Four tie points for two diagonal elastic retainers.
            for(x=[-21,21],y=[-21,21])translate([x,y,0]){
                translate([0,0,H-.15])cylinder(d=3.4,h=2.7);
                translate([0,0,H+2.4])cylinder(d=5.4,h=.9);
            }
            posts(SPLIT,9);
            registration(1);
            for(s=[-1,1]){
                // Vertical rails allow the active area to be aligned before tightening.
                block(s*(SCREEN_W/2+1.15),0,LCD_Z+.04,1.5,32,ROOF-LCD_Z+.1);
                for(k=[-1,1])translate([s*CLIP_X,k*CLIP_Y,CLIP_Z])
                    cylinder(d=6,h=ROOF-CLIP_Z+.15);
                block(s*11.8,-REAR_TO_CENTER+1.7,LCD_Z+PCB,5,1.2,ROOF-LCD_Z-PCB+.12);
                block(s*13.25,19.4,LCD_Z+PCB,4.4,1.3,ROOF-LCD_Z-PCB+.12);
            }
        }
        registration(2);
        for(s=[-1,1],k=[-1,1]){
            nut_slot(s,k);
            translate([s*CLIP_X,k*CLIP_Y,CLIP_Z-.1])cylinder(d=1.8,h=5.05);
        }
    }
}

module bottom_cover(){
    difference(){
        union(){
            intersection(){case_skin(true);block(0,0,-1,108,108,SPLIT+1);}
            posts(FLOOR-.15,SPLIT-FLOOR+.15);
            registration(0);
            for(s=[-1,1]){
                // Side guides leave the breadboard's mid-side moulding tabs clear.
                for(k=[-1,1])block(BB_X+s*(BB_W/2+1.25),(BB_Y0+BB_Y1)/2+k*14,FLOOR-.15,1.6,11,4);
                block(BB_X+s*11,BB_Y1+.9,FLOOR-.15,8,1.2,3.8);
                // Inertial module is bonded to a rigid electrically insulated pad.
                block(IMU_X,IMU_Y+s*(IMU_L/2+.95),FLOOR-.15,IMU_W-1,1.2,4.2);
            }
            block(IMU_X+IMU_W/2+1.1,IMU_Y,FLOOR-.15,1.5,IMU_L-2,4.2);
            block(IMU_X,IMU_Y,FLOOR-.15,IMU_W-1,IMU_L-1,IMU_PAD-1+.15);
            // Datum ribs for removable front acoustic guide, and its wire keep-out.
            for(s=[-1,1])block(3.78*s,25,FLOOR-.12,1.05,12,3.1);
        }
        block(0,REAR_END+2.5,FLOOR,THROAT,5,SPLIT-FLOOR+.2);
        for(s=[-1,1],k=[-1,1]){
            translate([s*POST_X,k*POST_Y,-.2]){
                cylinder(d=2.6,h=SPLIT+1);cylinder(d=4.6,h=2.5);
            }
        }
    }
}
module duct(){
    // Front sound entry to the upward port. Slide into guide ribs after wiring.
    end=ID/2-.20;
    difference(){
        union(){
            block(0,(end+MIC_Y-3)/2,AIR_Z-2.4,6.2,end-MIC_Y+3,4.8);
            block(0,25,FLOOR,5.8,12,AIR_Z-2.25-FLOOR);
        }
        bore((end+MIC_Y+.8)/2,AIR_Z,3.0,end-MIC_Y+2.8);
        hull()for(s=[-1,1])translate([s*.65,MIC_Y,AIR_Z-3.5])cylinder(d=3.4,h=4.5);
    }
}
// Jigs and electronic envelopes are excluded from the STL parts.
module device(n){
    if(n==0)block(BB_X,(BB_Y0+BB_Y1)/2,FLOOR,BB_W,BB_L,BB_T);
    if(n==1)block(USB_X,BB_Y0+11.4,USB_Z-3.05,18,22.5,1.45);
    if(n==2)block(USB_X,BB_Y0+1.65,USB_Z-1.6,9.4,7.3,3.2);
    if(n==3)translate([0,MIC_Y,MIC_Z-1.6])difference(){
        cylinder(d=MIC_D,h=1.6);
        translate([0,0,-.2])cylinder(d=1.0,h=2);
    }
    if(n==4)block(IMU_X,IMU_Y,FLOOR+IMU_PAD,IMU_W,IMU_L,1.6);
    if(n==5)block(IMU_X,IMU_Y+IMU_L/2-1.6,FLOOR+IMU_PAD+1.6,20.4,2.8,18);
    if(n==6)block(0,SCREEN_L/2-REAR_TO_CENTER,LCD_Z,SCREEN_W,SCREEN_L,PCB);
    if(n==7)block(0,-1.25,LCD_Z+PCB,32.2,36.5,GLASS);
    if(n==8)block(0,PIN_Y,LCD_Z-PIN_DROP,20.6,2.9,PIN_DROP);
    if(n==9)for(s=[-1,1])block(BB_X+s*13.5,(BB_Y0+BB_Y1)/2,BB_Z,4.9,BB_L-2.5,15);
    if(n==10)block(0,0,H-SEAT,P,P,P);
    if(n==11)for(s=[-1,1])block(USB_X+s*7.62,BB_Y0+11.4,BB_Z,2.54,20.32,USB_Z-3.05-BB_Z);
    if(n==12)for(s=[-1,1])block(0,MIC_Y+s*3.81,BB_Z,7.65,2.54,MIC_Z-1.6-BB_Z);
    if(n==13)block(0,0,LCD_Z+PCB+GLASS,ACTIVE,ACTIVE,.01);
    if(n==14)block(IMU_X,IMU_Y,FLOOR+IMU_PAD-1,IMU_W-1,IMU_L-1,1);
    // All four possible tab positions are reserved even though only two tabs exist.
    if(n==15)for(s=[-1,1])block(BB_X+s*(BB_W+TAB_OUT)/2,(BB_Y0+BB_Y1)/2,FLOOR,TAB_OUT,TAB_W,TAB_H);
    if(n==16)for(s=[-1,1])block(BB_X,(BB_Y0+BB_Y1)/2+s*(BB_L+TAB_OUT)/2,FLOOR,TAB_W,TAB_OUT,TAB_H);
    if(n==17){ // reserved wire volume above plug housings, stepped around clip rails
        block(0,-6,BB_Z+15,46,40,STACK_TOP-PCB-GLASS-BB_T-15);
        block(0,-6,BB_Z+15,27,40,STACK_TOP-BB_T-15);
    }
    if(n==18)for(s=[-1,1],k=[-1,1])translate([s*CLIP_X,k*CLIP_Y,CLIP_Z-3.7])cylinder(d=4.2,h=1.8);
}
module assembly(){
    color([.96,.95,.92,.35])top_shell();
    color([.88,.88,.83,.56])bottom_cover();
    color("slategray")clips();
    color("darkorange")duct();
    color([.3,.85,.65,.16])device(17);
    for(i=[0:18])if(i!=17)if(i==10)color([.36,.81,.95,.34])device(i);
    else color(["ivory","black","silver","purple","royalblue","gold",
        "royalblue","black","coral","darkorange","cyan","gold","gold","teal","gray","tomato","tomato","green","silver"][i])device(i);
}
// EXPORT_SWITCH
if(PART=="top_shell")top_shell();
else if(PART=="bottom_cover")bottom_cover();
else if(PART=="lcd_clip")translate([0,0,1.9])lcd_clip();
else if(PART=="duct")translate([0,0,-FLOOR])duct();
else if(PART=="fit_frame")translate([0,0,-ROOF])fit_frame();
else if(SECTION_CUT)difference(){assembly();translate([0,-50,-1])cube([60,100,110]);}
else assembly();
