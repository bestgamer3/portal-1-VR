/* Keep capture sizes bounded; never exceed the source dimensions. */
static unsigned validated_capture_scale(unsigned pct){return pct>=40&&pct<=100?pct:75;}
static unsigned capture_dimension(unsigned n,unsigned pct){unsigned v=n*validated_capture_scale(pct)/100;return v?v:1;}
