// Stage A.1 defines an interface only. Solar and desktop providers are unimplemented.
export type Clock = {utcMs:number; monotonicSeconds:number; zone:'Asia/Shanghai'; resumed:boolean}
export interface Location {latDegrees:number; eastLongitudeDegrees:number; altitudeM:number}
export type SolarState = {elevationDegrees:number; azimuthClockwiseFromNorth:number; sunriseUtcMs:number|null; sunsetUtcMs:number|null}
export interface SunProvider {sample(utcMs:number, site:Location):SolarState}
export type CalendarConfig = {targetLocalDate:string|null; targetLocalTime:string|null; zone:string; visible:boolean; opacity:number; size:number; offset:[number,number]; color:string; transition:boolean}
export type Inputs = {clock:Clock; solar:SolarState|null; calendar:CalendarConfig; windSeed:number; previewOnly:boolean}
export interface Compositor {resize(width:number,height:number,dpi:number):void; present(inputs:Inputs):void; dispose():void}
export interface DesktopHost {onVisibility(fn:(visible:boolean,fullScreen:boolean)=>void):void; onResume(fn:()=>void):void; onSettings(fn:(value:CalendarConfig)=>void):void}
