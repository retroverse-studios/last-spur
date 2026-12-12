; cart_rooms.inc: table of rooms (in ROOMTAB_SLICE = SL_TITLE).
;
; Room 0: Western Title   (MODE_COLOR, 192-line full-colour sunset marquee)
; Room 1: Options & Seed  (MODE_HIRES, 96x80 warm ivory-gold $1E)
; Room 2: Territory Map   (MODE_COLOR, 192-line colour Playfield map + 2x 48px banners)
; Room 3: Horizon Ride    (MODE_COLOR, 192-line colour ride + compass/gauges + 48px banner)

RoomType    .byte MODE_COLOR, MODE_HIRES, MODE_COLOR, MODE_COLOR
RoomCol     .byte $00,        $1E,        $00,        $00
RoomSlice   .byte SL_TITLE,   SL_OPTS,    SL_MAP,     SL_RIDE

RoomInitLo  .byte <(TitleInit-1), <(OptsInit-1), <(MapInit-1), <(RideInit-1)
RoomInitHi  .byte >(TitleInit-1), >(OptsInit-1), >(MapInit-1), >(RideInit-1)

RoomWorkLo  .byte <(TitleWork-1), <(OptsWork-1), <(MapWork-1), <(RideWork-1)
RoomWorkHi  .byte >(TitleWork-1), >(OptsWork-1), >(MapWork-1), >(RideWork-1)

RoomKernLo  .byte <(TitleKern-1), 0, <(MapKern-1), <(RideKern-1)
RoomKernHi  .byte >(TitleKern-1), 0, >(MapKern-1), >(RideKern-1)
