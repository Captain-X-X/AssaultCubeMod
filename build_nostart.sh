# rm -r assaultcube_mod/build/

clear
rm assaultcube_mod/bin/bin_unix/native_client
rm assaultcube_mod/build/native_client

cmake -S assaultcube_mod/. -B assaultcube_mod/build -DCMAKE_BUILD_TYPE=Debug
cmake --build assaultcube_mod/build -j$(nproc)
cp assaultcube_mod/build/native_client assaultcube_mod/bin/bin_unix/native_client