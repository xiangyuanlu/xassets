
#!/bin/sh

TARGETIP=192.168.2.75
EXENAME=xassets
TARGETPATH=/home/xbrother/app


arm-linux-strip ${EXENAME}
 
# make the target
# make
# kill gdbserver on target
ssh root@$TARGETIP killall ${EXENAME}
# remove old executable on target
ssh root@$TARGETIP rm ${TARGETPATH}/${EXENAME}

# copy over new executable
scp $EXENAME root@$TARGETIP:${TARGETPATH}

# start gdb on target (IS ONE LONG COMMAND)
ssh -n -f root@$TARGETIP "sh -c 'cd ${TARGETPATH}; nohup  ./${EXENAME} > /dev/null 2>&1 &'"