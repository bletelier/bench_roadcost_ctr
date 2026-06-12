set datafile separator ","
set encoding utf8

set terminal pdfcairo enhanced color font "Times,8" size 8.5cm,7cm
set output "draws/xy.pdf"

set multiplot layout 2,2 title "Average time [μs] vs compression ratio [%] of {/Courier from-x-to-y} query"

set title "Spatial {/Courier taxis-rev-geocod} "
set ylabel "Average Time (μs)"
unset xlabel
set xrange [0:100]
set grid
unset key

plot \
    "< tail -n +2 ../xy.csv | grep 'taxis_oporto_spatial_xy_rct,' | sort -t, -k3,3n" using (100.0*$8/139.0):4 with points pt 7 ps 0.4 title "{/Courier ROaD-CoSt}", \
    "< tail -n +2 ../xy.csv | grep 'taxis_oporto_spatial_xy_ctr,' | sort -t, -k3,3n" using (100.0*$8/139.0):4 with points pt 7 ps 0.4 title "{/Courier CTR}"

set title "Spatio-temporal {/Courier taxis-rev-geocod} "
unset ylabel
unset xlabel
set xrange [0:100]
set grid
unset key

plot \
    "< tail -n +2 ../xy.csv | grep 'taxis_oporto_spatiotemporal_xy_rct,' | sort -t, -k3,3n" using (100.0*$8/139.0):4 with points pt 7 ps 0.4 title "{/Courier ROaD-CoSt}", \
    "< tail -n +2 ../xy.csv | grep 'taxis_oporto_spatiotemporal_xy_ctr,' | sort -t, -k3,3n" using (100.0*$8/139.0):4 with points pt 7 ps 0.4 title "{/Courier CTR}"

set title "Spatial {/Courier taxis-grid-5001-5001} "
set xlabel "Compression ratio (%)"
set ylabel "Average Time (μs)"
set xrange [0:100]
set grid
unset key

plot \
    "< tail -n +2 ../xy.csv | grep 'taxis_cc_5001x5001_oporto_spatial_xy_rct,' | sort -t, -k3,3n" using (100.0*$8/998.0):4 with points pt 7 ps 0.4 title "{/Courier ROaD-CoSt}", \
    "< tail -n +2 ../xy.csv | grep 'taxis_cc_5001x5001_oporto_spatial_xy_ctr,' | sort -t, -k3,3n" using (100.0*$8/998.0):4 with points pt 7 ps 0.4 title "{/Courier CTR}"

set title "Spatio-temporal {/Courier taxis-grid-5001-5001} "
set xlabel "Compression ratio (%)"
unset ylabel
set xrange [0:100]
set grid
set key inside right center vertical
set key font ",7" 

plot \
    "< tail -n +2 ../xy.csv | grep 'taxis_cc_5001x5001_oporto_spatiotemporal_xy_rct,' | sort -t, -k3,3n" using (100.0*$8/998.0):4 with points pt 7 ps 0.4 title "{/Courier ROaD-CoSt}", \
    "< tail -n +2 ../xy.csv | grep 'taxis_cc_5001x5001_oporto_spatiotemporal_xy_ctr,' | sort -t, -k3,3n" using (100.0*$8/998.0):4 with points pt 7 ps 0.4 title "{/Courier CTR}"
unset multiplot
