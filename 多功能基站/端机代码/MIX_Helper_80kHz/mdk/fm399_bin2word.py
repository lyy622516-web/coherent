import os
import sys
from struct import *

# bin to word
def bin_word(binfile,wordfile):
    fbin = open(binfile,'rb')
    ftxt = open(wordfile,'w')
    result =''
    while 1:
        bindata = fbin.read(0x04)
        if len(bindata) == 0 :
            break
        result=''
        for i in range(0,len(bindata)):
            byte = unpack('B',bindata[len(bindata)-1-i])
            result+='%02X' % byte
        #end for    
        result+='\n'
        ftxt.write(result)
    fbin.close()
    ftxt.close()


if __name__ == "__main__":
    print '>>>bin to word text file for EDA tools'
    print sys.argv[0]
    print sys.argv[1]
    print sys.argv[2]

    bin_word(sys.argv[1],sys.argv[2])