product dcdsleep
    id "Monitor sleep for the Odyssey Dual Channel Display, v@VERSION@"
    image sw
        id "dcdsleep Software"
        version @BUILD@
        order 9999
        subsys base default
            id "dcdsleep X Server Library and Tools"
            replaces dcdsleep.sw.base 0 @BUILD@
            exp dcdsleep.sw.base
        endsubsys
    endimage
endproduct
