# Makes `web/android/`, the empty application the editor puts games into. Needs aapt, a JDK and dx
# (on Ubuntu: apt install aapt dalvik-exchange libandroid-23-java default-jdk-headless).
set -e
cd "$(dirname "$0")"
OUT=${1:-out}; JAR=${JAR:-/usr/lib/android-sdk/platforms/android-23/android.jar}
rm -rf build; mkdir -p build/classes "$OUT"
javac -nowarn -Xlint:-options -source 8 -target 8 -bootclasspath "$JAR" -d build/classes src/blood/game/*.java 2>&1 | grep -v "^Picked\|^Note" || true
# dx knows the classes of Java 7, and nothing newer is used here.
find build/classes -name "*.class" | while read f; do printf '\063' | dd of="$f" bs=1 seek=7 conv=notrunc status=none; done
dalvik-exchange --dex --output="$OUT/classes.dex" build/classes 2>&1 | grep -v "^Picked" || true
aapt package -f -M AndroidManifest.xml -S res -I "$JAR" -F build/base.apk 2>&1 | grep -v "^Picked" || true
unzip -o -q build/base.apk AndroidManifest.xml resources.arsc -d "$OUT"
unzip -l build/base.apk
rm -rf build
