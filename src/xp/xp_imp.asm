; Importzeiger der zwölf Vista-Funktionen auf die Thunks in xp_thunks.c (#3248). Liegen diese Objekte vor
; kernel32.lib, nimmt der Linker diese Zeiger statt der Importtabelle.
.386
.model flat

extern _xp_FlsAlloc@4:near
extern _xp_FlsFree@4:near
extern _xp_FlsGetValue@4:near
extern _xp_FlsSetValue@8:near
extern _xp_InitializeCriticalSectionEx@12:near
extern _xp_LCMapStringEx@36:near
extern _xp_AcquireSRWLockExclusive@4:near
extern _xp_ReleaseSRWLockExclusive@4:near
extern _xp_SleepConditionVariableSRW@16:near
extern _xp_WakeAllConditionVariable@4:near
extern _xp_TryAcquireSRWLockExclusive@4:near
extern _xp_GetLocaleInfoEx@16:near

.data
public __imp__FlsAlloc@4
public __imp__FlsFree@4
public __imp__FlsGetValue@4
public __imp__FlsSetValue@8
public __imp__InitializeCriticalSectionEx@12
public __imp__LCMapStringEx@36
public __imp__AcquireSRWLockExclusive@4
public __imp__ReleaseSRWLockExclusive@4
public __imp__SleepConditionVariableSRW@16
public __imp__WakeAllConditionVariable@4
public __imp__TryAcquireSRWLockExclusive@4
public __imp__GetLocaleInfoEx@16

__imp__FlsAlloc@4                      dd _xp_FlsAlloc@4
__imp__FlsFree@4                       dd _xp_FlsFree@4
__imp__FlsGetValue@4                   dd _xp_FlsGetValue@4
__imp__FlsSetValue@8                   dd _xp_FlsSetValue@8
__imp__InitializeCriticalSectionEx@12  dd _xp_InitializeCriticalSectionEx@12
__imp__LCMapStringEx@36                dd _xp_LCMapStringEx@36
__imp__AcquireSRWLockExclusive@4       dd _xp_AcquireSRWLockExclusive@4
__imp__ReleaseSRWLockExclusive@4       dd _xp_ReleaseSRWLockExclusive@4
__imp__SleepConditionVariableSRW@16    dd _xp_SleepConditionVariableSRW@16
__imp__WakeAllConditionVariable@4      dd _xp_WakeAllConditionVariable@4
__imp__TryAcquireSRWLockExclusive@4    dd _xp_TryAcquireSRWLockExclusive@4
__imp__GetLocaleInfoEx@16              dd _xp_GetLocaleInfoEx@16

end
