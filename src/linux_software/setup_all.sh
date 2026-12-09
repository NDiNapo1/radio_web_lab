#!/bin/bash
echo "Content-type: text/html" # Tells the browser what kind of content to expect
echo "" # An empty line. Mandatory, if it is missed the page content will not load
echo "<p><em>"
echo "loading PL...<br>"
fpgautil -b design_1_wrapper.bit.bin
echo "</p></em><p>"
echo "Configuring Codec...<br>"
./configure_codec.sh
echo "</p>"
echo "Statring UDP Streamer Program...<br>"
DEST_IP=$(echo "$QUERY_STRING" | sed -n 's/^.*ip_address=\([^&]*\).*$/\1/p' | sed 's/+/ /g')
killall udpstreamer 2>/dev/null
./udpstreamer "$DEST_IP"  > /tmp/udpstreamer.log 2>&1 < /dev/null &
echo "<p><em>All Done!</em></p>" 