# Các lệnh kiểm thử. Chạy trong thư mục samples/ bằng cả bash và myshell rồi so output.
# Lệnh nội trú và ngoại trú
echo hello world
echo -n abc
echo
ls
# Ngoặc đơn, ngoặc kép, backtick, backslash
echo 'single $HOME *.txt'
echo "double: HOME=$HOME"
echo "nested `echo inner`"
echo `echo backtick`
echo 'a'"b"c
echo \$HOME \*
echo "x `echo "a b"` y"
echo ~ ~/samples
# Biến môi trường
export GREETING=xin_chao
echo $GREETING ${GREETING}_ban
echo $KHONG_TON_TAI end
# Tách từ: kết quả $VAR và `..` không trong ngoặc thành nhiều đối số
cat `ls file*.txt`
wc -l `echo fruits.txt numbers.txt`
export F="  file1.txt   file2.txt  "
cat $F
echo "[$F]" [$F]
echo a`echo "b c"`d
export P="*.txt"
echo $P "$P"
# Wildcard * ?
echo *.txt
echo file?.txt
echo "*.txt"
echo *.khongco
# Redirect < > >>
echo dong1 > out.tmp
echo dong2 >> out.tmp
cat < out.tmp
wc -l < out.tmp
sort -n < numbers.txt > sorted.tmp
cat sorted.tmp
rm out.tmp sorted.tmp
# Pipe
cat fruits.txt | sort | uniq -c
cat numbers.txt | sort -n | head -3
ls *.txt | wc -l
echo so file txt: `ls *.txt | wc -l`
# cd
cd ..
cd samples
pwd
# Exit status
false
echo $?
true
echo $?
