; cart_rooms.inc: table of rooms (in ROOMTAB_SLICE = SL_TITLE).
;
; Room 0: Western Title   (MODE_COLOR, 192-line full-colour sunset marquee)
; Room 1: Options & Seed  (MODE_HIRES, 96x80 warm ivory-gold $1E)
; Room 2: Territory Map   (MODE_COLOR, 192-line colour Playfield map + 2x 48px banners)
; Room 3: Horizon Ride    (MODE_COLOR, 192-line colour ride + compass/gauges + 48px banner)
; Room 4: Town Street     (MODE_COLOR, 192-line colour Western street + Horse/Rider + 48px banner)
; Room 5: Town Building   (MODE_HIRES, 96x80 warm ivory-gold $1E Saloon/Depot/Sheriff/Livery)
; Room 6: Showdown        (MODE_COLOR, 192-line High Noon Quick-Draw duel + TIA audio)
; Room 7: Encounter Card  (MODE_HIRES, 96x80 warm ivory-gold $1E Saloon/Trail/Outlaw/Faction cards)
; Room 8: Story Cut Scene (MODE_HIRES, 96x80 illustrated Ghost Dispatch theater + living detail)
; Room 9: Trail Log       (MODE_HIRES, 96x80 80-bit / 25-digit Save & Restore password screen)

RoomType    .byte MODE_COLOR, MODE_HIRES, MODE_COLOR, MODE_COLOR, MODE_COLOR, MODE_HIRES, MODE_COLOR, MODE_HIRES, MODE_HIRES, MODE_HIRES
RoomCol     .byte $00,        $1E,        $00,        $00,        $00,        $1E,        $00,        $1E,        $1E,        $1E
RoomSlice   .byte SL_TITLE,   SL_OPTS,    SL_MAP,     SL_RIDE,    SL_STREET,  SL_BLDG,    SL_SHOW,    SL_CARD,    SL_STORY,   SL_TRAIL

RoomInitLo  .byte <(TitleInit-1), <(OptsInit-1), <(MapInit-1), <(RideInit-1), <(StreetInit-1), <(BldgInit-1), <(ShowInit-1), <(CardInit-1), <(StoryInit-1), <(TrailInit-1)
RoomInitHi  .byte >(TitleInit-1), >(OptsInit-1), >(MapInit-1), >(RideInit-1), >(StreetInit-1), >(BldgInit-1), >(ShowInit-1), >(CardInit-1), >(StoryInit-1), >(TrailInit-1)

RoomWorkLo  .byte <(TitleWork-1), <(OptsWork-1), <(MapWork-1), <(RideWork-1), <(StreetWork-1), <(BldgWork-1), <(ShowWork-1), <(CardWork-1), <(StoryWork-1), <(TrailWork-1)
RoomWorkHi  .byte >(TitleWork-1), >(OptsWork-1), >(MapWork-1), >(RideWork-1), >(StreetWork-1), >(BldgWork-1), >(ShowWork-1), >(CardWork-1), >(StoryWork-1), >(TrailWork-1)

RoomKernLo  .byte <(TitleKern-1), 0, <(MapKern-1), <(RideKern-1), <(StreetKern-1), 0, <(ShowKern-1), 0, 0, 0
RoomKernHi  .byte >(TitleKern-1), 0, >(MapKern-1), >(RideKern-1), >(StreetKern-1), 0, >(ShowKern-1), 0, 0, 0
