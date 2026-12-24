
		if (typeof TWC.I2.jobs == "undefined" || !TWC.I2.jobs)
		{
			TWC.I2.jobs =
			[
				
				{
					"name":"ClearANF Job",
					"security":"0",
					"summary":"Clear all ANF state flags, set IRD to primary channel.",
					"category":"",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"clearANF",
								"queue":"HighPriorityData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Store copy split",
					"security":"0",
					"summary":"Stores copy split files to specified location",
					"category":"Data",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"File."				
								
							}
							
							,
							{
								"name":"FileName",
								"type":"String",
								"_text":"File Name. Name of the file on the filesys."				
								
							}
							
							,
							{
								"name":"Location",
								"type":"String",
								"_text":"Location. Absolute path where the file is to be stored."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"storeMediaFile",
								"queue":"RoutineImage"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Bulletin Job",
					"security":"0",
					"summary":"Build/Rebuild playlist to scroll active bulletins.",
					"category":"",
					"param":[
						
							{
								"name":"Startup",
								"type":"Boolean",
								"_text":"Executioner Startup Job"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"bulletinJob",
								"queue":"HighPriorityData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test Bulletins",
					"security":"1",
					"summary":"Run the Bulletin Tester.",
					"category":"Test",
					"param":[
						
							{
								"name":"Duration",
								"type":"Int32",
								"_text":"Duration (minutes)"				
								
							}
							
							,
							{
								"name":"BulletinType",
								"type":"String",
								"_text":"Type"				
								
								,"inputMethod":"select"
									,"options":[
									
										{ "text":"Flood Warning", "value":"flood"},
										{ "text":"Thunderstorm Warning", "value":"thunderstorm"},
										{ "text":"Tornado Warning", "value":"tornado"}
									]
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"runBulletinTester",
								"queue":"RoutineData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test Text-To-Speech",
					"security":"0",
					"summary":"Translate text to spoken-word audio file.",
					"category":"Test",
					"param":[
						
							{
								"name":"ApplyRules",
								"type":"Boolean",
								"_text":"ApplyRules"				
								
							}
							
							,
							{
								"name":"Beep",
								"type":"Boolean",
								"_text":"Beep"				
								
							}
							
							,
							{
								"name":"Text",
								"type":"String",
								"_text":"Text"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"testTextToSpeechJob",
								"queue":"RoutineData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test Copysplit",
					"security":"0",
					"summary":"Send a copysplit file to the T2 offline decoder.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"Repeat",
								"type":"Int32",
								"_text":"Number of times to loop playback."				
								
							}
							
							,
							{
								"name":"PlaylistId",
								"type":"String",
								"_text":"Copysplit playlist id."				
								
							}
							
							,
							{
								"name":"DurationFrames",
								"type":"Int32",
								"_text":"Copysplit play duration frames."				
								
							}
							
							,
							{
								"name":"DurationSeconds",
								"type":"Int32",
								"_text":"Copysplit play duration seconds."				
								
							}
							
							,
							{
								"name":"StartFrame",
								"type":"Int32",
								"_text":"Copysplit start frame."				
								
							}
							
							,
							{
								"name":"StartTime",
								"type":"String",
								"_text":"Copysplit start time."				
								
							}
							
							,
							{
								"name":"File",
								"type":"String",
								"_text":"File or list of files separated by | character to enqueue into the board."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"testCopysplit",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"XML File Viewer",
					"security":"0",
					"summary":"Dumps the contents of an XML file to the Remote Management screen.  QueueName is not required",
					"category":"",
					"param":[
						
							{
								"name":"Path",
								"type":"String",
								"_text":"Path of the XML file to open."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"xmlFileViewerJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Log Message",
					"security":"0",
					"summary":"logs a message to the log file.",
					"category":"",
					"param":[
						
							{
								"name":"Message",
								"type":"String",
								"_text":"The message to log."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"logMessage",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test",
					"security":"0",
					"summary":"Test job that logs the fact that it is running.",
					"category":"",
					"param":[
						
							{
								"name":"Floatval",
								"type":"Double",
								"_text":"Float value."				
								
							}
							
							,
							{
								"name":"Intval",
								"type":"Int32",
								"_text":"Integer value."				
								
							}
							
							,
							{
								"name":"Doom",
								"type":"Boolean",
								"_text":"Boolean value."				
								
							}
							
							,
							{
								"name":"Booga",
								"type":"String",
								"_text":"String value."				
								
							}
							
							,
							{
								"name":"Wait",
								"type":"Int32",
								"_text":"Time to sleep."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"test",
								"queue":"RoutineData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Reprocess BERecords",
					"security":"0",
					"summary":"Generate DerivedBECraws, DerivedBEHeadline, and DerivedBEMarine based on previously saved DerivedBERecords",
					"category":"JobManagement",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"reProcessBERecordsJob",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Cancel Playlist",
					"security":"1",
					"summary":"Cancels a playlist which has been loaded or is running in the RenderController.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"State",
								"type":"String",
								"_text":"State."				
								
							}
							
							,
							{
								"name":"StartTime",
								"type":"String",
								"_text":"Start Time."				
								
							}
							
							,
							{
								"name":"PresentationId",
								"type":"String",
								"_text":"Presentation Id."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"cancelPres",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Load Playlist",
					"security":"1",
					"summary":"Creates a playlist using the PlaylistBuilder which is then loaded into the RenderController.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"Iteration",
								"type":"Int32",
								"_text":"Iteration."				
								
							}
							
							,
							{
								"name":"TagInstanceId",
								"type":"String",
								"_text":"TagInstanceId."				
								
							}
							
							,
							{
								"name":"Logo",
								"type":"String",
								"_text":"Logo."				
								
							}
							
							,
							{
								"name":"Duration",
								"type":"Int32",
								"_text":"Duration of the Presentation."				
								
							}
							
							,
							{
								"name":"PresentationId",
								"type":"String",
								"_text":"Id of the Playlist."				
								
							}
							
							,
							{
								"name":"Flavor",
								"type":"String",
								"_text":"Flavor."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"loadPres",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Run Playlist",
					"security":"1",
					"summary":"Runs a playlist with the RenderController.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"StartTime",
								"type":"String",
								"_text":"Start Time."				
								
							}
							
							,
							{
								"name":"PresentationId",
								"type":"String",
								"_text":"Presentation Id."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"runPres",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Load and Run Playlist",
					"security":"1",
					"summary":"Creates a playlist using the PlaylistBuilder which is then loaded into the RenderController and Runs",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"Iteration",
								"type":"Int32",
								"_text":"Iteration"				
								
							}
							
							,
							{
								"name":"PreRoll",
								"type":"String",
								"_text":"PreRoll"				
								
							}
							
							,
							{
								"name":"TagInstanceId",
								"type":"String",
								"_text":"TagInstanceId."				
								
							}
							
							,
							{
								"name":"Logo",
								"type":"String",
								"_text":"Logo."				
								
							}
							
							,
							{
								"name":"Duration",
								"type":"Int32",
								"_text":"Duration of the Presentation."				
								
							}
							
							,
							{
								"name":"PresentationId",
								"type":"String",
								"_text":"Id of the Playlist."				
								
							}
							
							,
							{
								"name":"Flavor",
								"type":"String",
								"_text":"Flavor."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"loadRunPres",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test Local",
					"security":"1",
					"summary":"This job will run a 2 minute local with flavor M",
					"category":"Test",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"testLocalJob",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Test Ldl",
					"security":"1",
					"summary":"This job will run a 2 minute lower display line with flavor C.",
					"category":"Test",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"testLdlJob",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Execute RenderScript.",
					"security":"0",
					"summary":"Send render-script file to RenderController for execution.  Dynamic playlist logic is bypassed.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"The render-script file to run."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"runRenderScript",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Execute UpdateVizDpFilesJob",
					"security":"0",
					"summary":"Sends command to RenderController to update dp files.",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"DpFilePath",
								"type":"String",
								"_text":"Dp file path."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"updateVizDpFilesJob",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set ANF Display Mode",
					"security":"1",
					"summary":"Set ANF Display Mode using a configuration file.",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setANFDisplay",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set ANF Configuration",
					"security":"1",
					"summary":"Set ANF configuration settings using a file.",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setANFConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set State",
					"security":"1",
					"summary":"Sets the ANF state to on or off",
					"category":"PlaylistManagement",
					"param":[
						
							{
								"name":"StateType",
								"type":"String",
								"_text":"State Type."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setState",
								"queue":"HighPriority"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Cancel Job",
					"security":"1",
					"summary":"Cancels a job given either an id or a work request. QueueName is not required",
					"category":"JobManagement",
					"param":[
						
							{
								"name":"QueueName",
								"type":"String",
								"_text":"Name of the Queue."				
								
							}
							
							,
							{
								"name":"CancelWorkRequest",
								"type":"String",
								"_text":"WorkRequest to cancel."				
								
							}
							
							,
							{
								"name":"JobToCancelId",
								"type":"UInt64",
								"_text":"JobID to cancel."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"cancelJob",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clear Queue",
					"security":"0",
					"summary":"Clears a queue.",
					"category":"JobManagement",
					"param":[
						
							{
								"name":"QueueName",
								"type":"String",
								"_text":"Name of the Queue."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"clearQueueJob",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Queue Status",
					"security":"2",
					"summary":"Report the status of the job queues in the Executioner process.",
					"category":"JobManagement",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getQueueStatus",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Reboot",
					"security":"0",
					"summary":"Shutdown the I2 Service and reboot the local machine.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"rebootStar",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Restart I2 Service",
					"security":"0",
					"summary":"Restart the processes managed by the I2 Service.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"restartI2Service",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Restart Process",
					"security":"0",
					"summary":"Restarts a process managed by the I2 Service.",
					"category":"",
					"param":[
						
							{
								"name":"ProcessName",
								"type":"String",
								"_text":"The name of the process to restart."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"restartProcess",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get I2Process Status",
					"security":"2",
					"summary":"Shows the status of processes managed by the I2 Service. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getI2ProcessStatus",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Tsii Config",
					"security":"1",
					"summary":"Set Tsii Config",
					"category":"I2HDConfiguration",
					"param":[
						
							{
								"name":"DeviceType",
								"type":"String",
								"_text":"Device Type."				
								
							}
							
							,
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsiiConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Tsii Encoder Config",
					"security":"1",
					"summary":"Sends config values to configure Encoder Board",
					"category":"I2HDConfiguration",
					"param":[
						
							{
								"name":"TStormEncoderDpiPid",
								"type":"String",
								"_text":"TSTORM_ENC_DPI_PID (dflt 220)"				
								
							}
							
							,
							{
								"name":"TStormEncoderPmtPid",
								"type":"String",
								"_text":"TSTORM_ENC_PMT_PID (dflt 31)"				
								
							}
							
							,
							{
								"name":"TStormEncoderVidPid",
								"type":"String",
								"_text":"TSTORM_ENC_VID_PID (dflt 32)"				
								
							}
							
							,
							{
								"name":"TStormEncoderAudPid",
								"type":"String",
								"_text":"TSTORM_ENC_AUD_PID (dflt 33)"				
								
							}
							
							,
							{
								"name":"TStormEncoderTSRate",
								"type":"String",
								"_text":"TSTORM_ENC_TSRATE (dflt 15000000)"				
								
							}
							
							,
							{
								"name":"TStormEncoderAudDelay",
								"type":"String",
								"_text":"TSTORM_ENC_AUD_DELAY (dflt -3920)"				
								
							}
							
							,
							{
								"name":"TStormEncoderTTL",
								"type":"String",
								"_text":"TSTORM_ENC_TTL (dflt 10)"				
								
							}
							
							,
							{
								"name":"UdpOut",
								"type":"String",
								"_text":"UDP_OUT, in the form 'udp:[ip address]:port'"				
								
							}
							
							,
							{
								"name":"BoardIpType",
								"type":"String",
								"_text":"BRD_IP_TYPE, either 'static' or 'dynamic'"				
								
							}
							
							,
							{
								"name":"BoardIpAddress",
								"type":"String",
								"_text":"BRD_IP_ADDR, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardIpMask",
								"type":"String",
								"_text":"BRD_IP_MASK, ex.(255.255.252.0)"				
								
							}
							
							,
							{
								"name":"BoardIpBroadcast",
								"type":"String",
								"_text":"BRD_IP_BROADCAST, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardIpGateway",
								"type":"String",
								"_text":"BRD_IP_GATEWAY, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardType",
								"type":"String",
								"_text":"BOARD_TYPE"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsiiEncoderConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Tsii Decoder Config",
					"security":"1",
					"summary":"Sends config values to configure Decoder Board",
					"category":"I2HDConfiguration",
					"param":[
						
							{
								"name":"TStormOnlineDecoderDPIPid",
								"type":"String",
								"_text":"TSTORM_ONL_DEC_DPI_PID (dflt 220)"				
								
							}
							
							,
							{
								"name":"TStormOnlineDecoderAudioPid",
								"type":"String",
								"_text":"TSTORM_ONL_DEC_AUD_PID (dflt 210)"				
								
							}
							
							,
							{
								"name":"TStormOnlineDecoderVideoPid",
								"type":"String",
								"_text":"TSTORM_ONL_DEC_VID_PID (dflt 208)"				
								
							}
							
							,
							{
								"name":"TStormOnlineDecoderPCRPid",
								"type":"String",
								"_text":"TSTORM_ONL_DEC_PCR_PID (dflt 208)"				
								
							}
							
							,
							{
								"name":"TStormOnlineDecoderDATPid",
								"type":"String",
								"_text":"TSTORM_ONL_DEC_DAT_PID (dflt 1561)"				
								
							}
							
							,
							{
								"name":"TStormDfltBKGVideoSrc",
								"type":"String",
								"_text":"TSTORM_DFLT_BKG_VID_SRC (dflt 2)"				
								
							}
							
							,
							{
								"name":"UdpIn",
								"type":"String",
								"_text":"UDP_IN, in the form 'udp:[ip address]:port'"				
								
							}
							
							,
							{
								"name":"BoardIpType",
								"type":"String",
								"_text":"BRD_IP_TYPE, either 'static' or 'dynamic'"				
								
							}
							
							,
							{
								"name":"BoardIpAddress",
								"type":"String",
								"_text":"BRD_IP_ADDR, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardIpMask",
								"type":"String",
								"_text":"BRD_IP_MASK, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardIpBroadcast",
								"type":"String",
								"_text":"BRD_IP_BROADCAST, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardIpGateway",
								"type":"String",
								"_text":"BRD_IP_GATEWAY, in the form of ip"				
								
							}
							
							,
							{
								"name":"UdpSrcAddress",
								"type":"String",
								"_text":"UDP_SRC_ADDR, in the form of ip"				
								
							}
							
							,
							{
								"name":"BoardType",
								"type":"String",
								"_text":"BOARD_TYPE"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsiiDecoderConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Pipeline Encoder Config",
					"security":"1",
					"summary":"Sends config values from a file to configure Encoder",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setPipelineEncoderConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Pipeline Decoder Config",
					"security":"1",
					"summary":"Sends config values from a file to configure Decoder",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setPipelineDecoderConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Pipeline Encoder Parameters",
					"security":"1",
					"summary":"Sends config values to configure Encoder",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"DolbyCert",
								"type":"String",
								"_text":"Certified Dolby"				
								
							}
							
							,
							{
								"name":"EncOutPgmHd",
								"type":"String",
								"_text":"HD Program number"				
								
							}
							
							,
							{
								"name":"EncOutPgm",
								"type":"String",
								"_text":"SD Program number"				
								
							}
							
							,
							{
								"name":"EncOutAudPidHd",
								"type":"String",
								"_text":"HD Audio PID"				
								
							}
							
							,
							{
								"name":"EncOutVidPidHd",
								"type":"String",
								"_text":"HD Video PID"				
								
							}
							
							,
							{
								"name":"EncOutVidBpsHd",
								"type":"String",
								"_text":"HD Encoder ES bps"				
								
							}
							
							,
							{
								"name":"EncOutVidBps",
								"type":"String",
								"_text":"SD Encoder ES bps"				
								
							}
							
							,
							{
								"name":"VideoFmt",
								"type":"String",
								"_text":"Video Format Option"				
								
							}
							
							,
							{
								"name":"UdpOut",
								"type":"String",
								"_text":"Encoder output, in the form of 'udp:[ip address]:port'"				
								
							}
							
							,
							{
								"name":"PipelineEncoderTTL",
								"type":"String",
								"_text":"Encoder multicast output mc-ttl (dflt 16)"				
								
							}
							
							,
							{
								"name":"PipelineEncoderTSRate",
								"type":"String",
								"_text":"Encoder output total bits/sec, valid range: 3.0 to 9.0 MBps (dflt 4500000)"				
								
							}
							
							,
							{
								"name":"PipelineEncoderAudPid",
								"type":"String",
								"_text":"Encoder output audio PID (dflt 33)"				
								
							}
							
							,
							{
								"name":"PipelineEncoderVidPid",
								"type":"String",
								"_text":"Encoder output video PID (dflt 32)"				
								
							}
							
							,
							{
								"name":"PipelineEncoderPmtPid",
								"type":"String",
								"_text":"Encoder output PMT PID (dflt 31)"				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setPipelineEncoderParameters",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Pipeline Decoder Parameters",
					"security":"1",
					"summary":"Sends config values to configure Decoder",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"AnfNielsenSid",
								"type":"String",
								"_text":"Nielsen SID for ANF (SD/PC,&lt;sid&gt;,&lt;check&gt;)"				
								
							}
							
							,
							{
								"name":"NielsenSidHd",
								"type":"String",
								"_text":"HD Nielsen SID (SD/PC,&lt;sid&gt;,&lt;check&gt;)"				
								
							}
							
							,
							{
								"name":"DpiDur",
								"type":"String",
								"_text":"DPI default duration (secs)"				
								
							}
							
							,
							{
								"name":"DpiOpts",
								"type":"String",
								"_text":"DPI options"				
								
							}
							
							,
							{
								"name":"H264",
								"type":"String",
								"_text":"Input is h.264 (1 for h.264, 0 for MPEG)"				
								
							}
							
							,
							{
								"name":"UdpSrcAddress",
								"type":"String",
								"_text":"Broadcast input source IP, in the form of IP address"				
								
							}
							
							,
							{
								"name":"UdpIn",
								"type":"String",
								"_text":"Broadcast input, in the form of 'udp:[ip address]:port'"				
								
							}
							
							,
							{
								"name":"GpiPid",
								"type":"String",
								"_text":"DPI PID for GPI, this PID is selected from the DPI PID list"				
								
							}
							
							,
							{
								"name":"EnableCompositeOut",
								"type":"String",
								"_text":"Enable output to Cirrus, 1=Enable (dflt 1)"				
								
							}
							
							,
							{
								"name":"DpiPidList",
								"type":"String",
								"_text":"DPI PID list, contains 0 to 8 PIDs, separated by colons, e.g. '50:51:52:220:221:260:261:262'"				
								
							}
							
							,
							{
								"name":"DefaultNielsenSid",
								"type":"String",
								"_text":"Default Nielsen SID"				
								
							}
							
							,
							{
								"name":"DefaultNielsenMode",
								"type":"String",
								"_text":"Default Nielsen Mode (dflt 3)"				
								
							}
							
							,
							{
								"name":"EnableNielsenSupport",
								"type":"String",
								"_text":"Enable Nielsen Support (dflt 0)"				
								
							}
							
							,
							{
								"name":"PipelineDecoderDATPid",
								"type":"String",
								"_text":"TWC UDP data PID, -1 to disable (dflt 1561)"				
								
							}
							
							,
							{
								"name":"PipelineDecoderAudioPid",
								"type":"String",
								"_text":"Decoder input audio PID (dflt 0)"				
								
							}
							
							,
							{
								"name":"PipelineDecoderVideoPid",
								"type":"String",
								"_text":"Decoder input video PID (dflt 0)"				
								
							}
							
							,
							{
								"name":"PipelineDecoderProgramNumber",
								"type":"String",
								"_text":"MPEG program number, valid range: 1 to 255"				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setPipelineDecoderParameters",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Ad Decision Data",
					"security":"1",
					"summary":"Stores Ad Decision Data.",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setAdDecisionData",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Software Decoder Configuration",
					"security":"1",
					"summary":"Set software decoder configuration settings using a file.",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setSWDecoderConfig",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Configure IRD",
					"security":"1",
					"summary":"Configure the IRD",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"File to use"				
								
								,"inputMethod":"select"
									,"options":[
									
										{ "text":"Certify I1 DSR", "value":".\\IRD\\CertifyI1Dsr.bat"},
										{ "text":"Certify I2HD DSR", "value":".\\IRD\\CertifyI2HDDsr.bat"},
										{ "text":"Certify I2HD Drop-In DSR", "value":".\\IRD\\CertifyI2HDDsrDropIn.bat"},
										{ "text":"Certify I2JR DSR", "value":".\\IRD\\CertifyI2JrDsr.bat"},
										{ "text":"Certify I2XD DSR", "value":".\\IRD\\CertifyI2XDDsr.bat"},
										{ "text":"Run 4410MD Installer", "value":".\\IRD\\Run4410MDInstaller.bat"},
										{ "text":"Run I1 Installer", "value":".\\IRD\\RunI1Installer.bat"},
										{ "text":"RunI2AMC11Installer", "value":".\\IRD\\RunI2AMC11Installer.bat"},
										{ "text":"Run I2HD Drop-In Installer", "value":".\\IRD\\RunI2HDDropInInstaller.bat"},
										{ "text":"Run I2HD Installer", "value":".\\IRD\\RunI2HDInstaller.bat"},
										{ "text":"Run I2JR Installer", "value":".\\IRD\\RunI2JrInstaller.bat"},
										{ "text":"RunI2XDInstaller", "value":".\\IRD\\RunI2XDInstaller.bat"}
									]
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"configureIRD",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Alternative Volatile Directory",
					"security":"0",
					"summary":"Removes old files from the alternative volatile directory.(D-Drive)",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpAltVolatileJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Events",
					"security":"0",
					"summary":"Removes old files from the Events directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpEventsJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Derived Image Cuts",
					"security":"0",
					"summary":"Removes old image cuts from the Data/ImageCuts directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpImageCutsJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Logs",
					"security":"0",
					"summary":"Removes old files from the logs directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpLogsJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Movie Directory",
					"security":"0",
					"summary":"Removes old files from the movies directory.(D:/TWC/I2/Movies)",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpMoviesFolderJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean viz NoConsole Logs",
					"security":"0",
					"summary":"Removes old files from the viz logs directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpNoConsoleLogsJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Viz runtime scenes",
					"security":"0",
					"summary":"Removes all of the temporary .peak files in the _rumtime directories.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpVizRuntimeScenesJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Vocal Clips",
					"security":"0",
					"summary":"Removes old files from the Volatile/VocalClips directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpVocalClipsJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean Volatile",
					"security":"0",
					"summary":"Removes old files from the volatile directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpVolatileJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean InvalidStarBundles",
					"security":"0",
					"summary":"Removes old files from the InvalidStarBundles directory.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"cleanUpInvalidStarBundlesJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clear Data",
					"security":"0",
					"summary":"Deletes all files in the Data directory tree.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"clearData",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clear Images",
					"security":"0",
					"summary":"Deletes all files in the Data/Image folder that are older than 1 day.",
					"category":"Cleanup",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"clearOrigImages",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clean DAL",
					"security":"0",
					"summary":"Removes expired entries from the Data Access Layer.",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"RecordType",
								"type":"String",
								"_text":"Allows to specify that only specific record type will be deleted. Omitted or empty string mean all records"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"cleanDALJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clear Catalog",
					"security":"0",
					"summary":"Deletes all files in a catalog directory tree.",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"Catalog",
								"type":"String",
								"_text":"The Catalog name"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"clearCatalog",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Installed Products",
					"security":"0",
					"summary":"Gets products from the System\\Upgrades\\Catalogs.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getInstalledProducts",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Cancel Upgrade",
					"security":"0",
					"summary":"Removes a stored or staged new release.",
					"category":"Install",
					"param":[
						
							{
								"name":"ReleaseName",
								"type":"String",
								"_text":"Release to cancel."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"cancelUpgrade",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Display Upgrades",
					"security":"1",
					"summary":"Displays a list of pending upgrades.",
					"category":"Install",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"displayUpgrades",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Store Upgrade",
					"security":"0",
					"summary":"Puts the upgrade file to Managed\\System\\Upgrades\\Pending directory",
					"category":"Install",
					"param":[
						
							{
								"name":"ReleaseName",
								"type":"String",
								"_text":"New filename to store as."				
								
							}
							
							,
							{
								"name":"File",
								"type":"String",
								"_text":"Path to filename to store."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"storeUpgrade",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Stage Upgrade",
					"security":"0",
					"summary":"Stages new release.",
					"category":"Install",
					"param":[
						
							{
								"name":"InstallImmediately",
								"type":"Boolean",
								"_text":"Install Immediately?"				
								
							}
							
							,
							{
								"name":"ReleaseName",
								"type":"String",
								"_text":"Release to stage."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"stageUpgrade",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Install Upgrades",
					"security":"1",
					"summary":"Installs new releases.",
					"category":"Install",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"installUpgrades",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Provision headend",
					"security":"1",
					"summary":"Retreives files from iBoss that are specific to this headend",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path to output file name."				
								
							}
							
							,
							{
								"name":"HeadendId",
								"type":"String",
								"_text":"HeadendId"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"provisionHeadend",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Send reply to IBoss",
					"security":"1",
					"summary":"Sends a command reply back to IBoss.",
					"category":"",
					"param":[
						
							{
								"name":"Response",
								"type":"String",
								"_text":"Response Document."				
								
							}
							
							,
							{
								"name":"Success",
								"type":"Boolean",
								"_text":"Success or failure of the action."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"replyToIBoss",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Change Headend",
					"security":"1",
					"summary":"Changes headend to new value, validating that the current headend is equal to OldHeadendId",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path to filename containing old and new headend id's."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"changeHeadendId",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Store OCM movie",
					"security":"0",
					"summary":"Stores OCM movie file to specified location and updates datastore",
					"category":"Data",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"File to process. This is the pathname to the volatile file."				
								
							}
							
							,
							{
								"name":"FileName",
								"type":"String",
								"_text":"File Name. Target filename after processing and renaming."				
								
							}
							
							,
							{
								"name":"Location",
								"type":"String",
								"_text":"Location. Absolute path where the file is to be stored."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"storeOCMMovieFile",
								"queue":"RoutineImage"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Store Image",
					"security":"0",
					"summary":"Cuts and stores an image.",
					"category":"Data",
					"param":[
						
							{
								"name":"FileExtension",
								"type":"String",
								"_text":"File Extension, .tiff, .tif, .bfg"				
								
							}
							
							,
							{
								"name":"File",
								"type":"String",
								"_text":"Path to the filename."				
								
							}
							
							,
							{
								"name":"IssueTime",
								"type":"String",
								"_text":"Issue time in format: MM/dd/yyyy HH:mm:ss"				
								
							}
							
							,
							{
								"name":"Location",
								"type":"String",
								"_text":"Location.[US, PR, HI, AK]"				
								
							}
							
							,
							{
								"name":"ImageType",
								"type":"String",
								"_text":"Image Type.[Radar, Map, etc.]"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"storePriorityImage",
								"queue":"HighPriorityImage"
							}
							
							 ,
							{
								"name":"storeImage",
								"queue":"RoutineImage"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Data Record",
					"security":"1",
					"summary":"Retrieve a record from the Data Access Layer.",
					"category":"Data",
					"param":[
						
							{
								"name":"Key",
								"type":"String",
								"_text":"The record's key."				
								
							}
							
							,
							{
								"name":"RecordType",
								"type":"String",
								"_text":"The record type to retrieve."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getData",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Data Keys",
					"security":"1",
					"summary":"Retrieve an Xml document listing all the keys for a particular DataRecord type.",
					"category":"Data",
					"param":[
						
							{
								"name":"RecordType",
								"type":"String",
								"_text":"The record type to retrieve."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getDataKeys",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Data Types",
					"security":"1",
					"summary":"Retrieve an Xml document listing all the DataRecord and DataView types in DAL.",
					"category":"Data",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getDataTypes",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Change User Password",
					"security":"0",
					"summary":"Changes user's password to a new value",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path to filename containing passwords."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"changePassword",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Initiate backchannel information FTP",
					"security":"1",
					"summary":"Tries to send accumulated backchannel files using ftp, retries until configurable max is reached.",
					"category":"",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"ftpBackChannelFile",
								"queue":"BackChannel"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Zip BackChannelInfo",
					"security":"0",
					"summary":"Zips the back channel information into 1 zip file.",
					"category":"",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"zipBackChannelInfo",
								"queue":"BackChannel"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get System Event Log",
					"security":"0",
					"summary":"Gets entries from system's EventLog.",
					"category":"Status",
					"param":[
						
							{
								"name":"EventLogDate",
								"type":"DateTime",
								"_text":"EventLog date as (MM/dd/yyyy)."				
								
							}
							
							,
							{
								"name":"EventLogType",
								"type":"String",
								"_text":"EventLog type."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getSystemEventLog",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get System Status",
					"security":"1",
					"summary":"Gets Various system hardware and software information through a series of python scripts.",
					"category":"Status",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getSystemStatus",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Encoder and Decoder Health",
					"security":"1",
					"summary":"Gets health of the encoder and decoder through a series of python scripts.",
					"category":"Status",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getEncoderDecoderHealth",
								"queue":"Status"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get BIOS Info",
					"security":"2",
					"summary":"Returns information about BIOS installed on the Star. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBiosInfo",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Sync StarBundle Versions Job",
					"security":"1",
					"summary":"Sync StarBundleVersion(s) with whats on disk",
					"category":"Data",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"syncStarBundleVersions",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve BackChannel NIC Properties",
					"security":"2",
					"summary":"Get BackChannel NIC TCP/IP Properties",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBackChannelNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve TS_In NIC Properties",
					"security":"2",
					"summary":"Get TS_In NIC TCP/IP Properties",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getTsInNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve TS_Out NIC Properties",
					"security":"2",
					"summary":"Get TS_Out NIC TCP/IP Properties",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getTsOutNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve Alternate_TS_Out NIC Properties",
					"security":"1",
					"summary":"Get Alternate_TS_Out NIC TCP/IP Properties",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getAlternateTsOutNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve All NICs Properties",
					"security":"1",
					"summary":"Get All NICs TCP/IP Properties",
					"category":"",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getAllNicsPropertiesJob",
								"queue":"Background"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set BackChannel NIC Properties",
					"security":"2",
					"summary":"Set BackChannel NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.",
					"category":"",
					"param":[
						
							{
								"name":"Dns2",
								"type":"String",
								"_text":"Backchannel DNS 2 (Alternate Dns)."				
								
							}
							
							,
							{
								"name":"Dns1",
								"type":"String",
								"_text":"Backchannel DNS 1 (Preferred Dns)."				
								
							}
							
							,
							{
								"name":"Gateway",
								"type":"String",
								"_text":"Backchannel Gateway."				
								
							}
							
							,
							{
								"name":"Netmask",
								"type":"String",
								"_text":"Backchannel Netmask."				
								
							}
							
							,
							{
								"name":"IpAddress",
								"type":"String",
								"_text":"Backchannel IP Address."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setBackChannelNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set TS_In NIC Properties",
					"security":"1",
					"summary":"Set TS_In NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"Dns2",
								"type":"String",
								"_text":"TS_In DNS 2 (Alternate Dns)."				
								
							}
							
							,
							{
								"name":"Dns1",
								"type":"String",
								"_text":"TS_In DNS 1 (Preferred Dns)."				
								
							}
							
							,
							{
								"name":"Gateway",
								"type":"String",
								"_text":"TS_In Gateway."				
								
							}
							
							,
							{
								"name":"Netmask",
								"type":"String",
								"_text":"TS_In Netmask."				
								
							}
							
							,
							{
								"name":"IpAddress",
								"type":"String",
								"_text":"TS_In IP Address."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsInNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set TS_Out NIC Properties",
					"security":"1",
					"summary":"Set TS_Out NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"Dns2",
								"type":"String",
								"_text":"TS_Out DNS 2 (Alternate Dns)."				
								
							}
							
							,
							{
								"name":"Dns1",
								"type":"String",
								"_text":"TS_Out DNS 1 (Preferred Dns)."				
								
							}
							
							,
							{
								"name":"Gateway",
								"type":"String",
								"_text":"TS_Out Gateway."				
								
							}
							
							,
							{
								"name":"Netmask",
								"type":"String",
								"_text":"TS_Out Netmask."				
								
							}
							
							,
							{
								"name":"IpAddress",
								"type":"String",
								"_text":"TS_Out IP Address."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsOutNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Alternate_TS_Out NIC Properties",
					"security":"1",
					"summary":"Set Alternate_TS_Out NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"RunSSHServer",
								"type":"String",
								"_text":"Run SSH server, 0=Disable, 1=Enable (dflt 0)."				
								
							}
							
							,
							{
								"name":"Dns2",
								"type":"String",
								"_text":"Alternate_TS_Out DNS 2 (Alternate Dns)."				
								
							}
							
							,
							{
								"name":"Dns1",
								"type":"String",
								"_text":"Alternate_TS_Out DNS 1 (Preferred Dns)."				
								
							}
							
							,
							{
								"name":"Gateway",
								"type":"String",
								"_text":"Alternate_TS_Out Gateway."				
								
							}
							
							,
							{
								"name":"Netmask",
								"type":"String",
								"_text":"Alternate_TS_Out Netmask."				
								
							}
							
							,
							{
								"name":"IpAddress",
								"type":"String",
								"_text":"Alternate_TS_Out IP Address."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setAlternateTsOutNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set BackChannel NIC",
					"security":"1",
					"summary":"Set BackChannel NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.",
					"category":"",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setBackChannelNic",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set TS_In NIC",
					"security":"1",
					"summary":"Set TS_In NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsInNic",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set TS_Out NIC",
					"security":"1",
					"summary":"Set TS_Out NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setTsOutNic",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Alternate_TS_Out NIC",
					"security":"1",
					"summary":"Set Alternate_TS_Out NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setAlternateTsOutNic",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set Utility NIC",
					"security":"1",
					"summary":"Set Utility NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.",
					"category":"I2HDConfiguration",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setUtilityNic",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Headline Job",
					"security":"0",
					"summary":"Get, sort and store bulletin headlines.",
					"category":"",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"headlineJob",
								"queue":"HighPriorityData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Heartbeat",
					"security":"0",
					"summary":"Will run Heartbeat command based on params supplied.",
					"category":"",
					"param":[
						
							{
								"name":"Time",
								"type":"String",
								"_text":"Host Time."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"heartbeat",
								"queue":"Heartbeat"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Store Data",
					"security":"0",
					"summary":"Stores Xml data into the DataAccess layer.",
					"category":"Data",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path of the file to process."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"storeData",
								"queue":"RoutineData"
							}
							
							 ,
							{
								"name":"storePriorityData",
								"queue":"HighPriorityData"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Apply StarBundle",
					"security":"0",
					"summary":"Apply pending StarBundles if the time has come",
					"category":"Data",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"applyStarBundle",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Stage StarBundle",
					"security":"0",
					"summary":"Stage a StarBundle to be applied.",
					"category":"Data",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Path to filename to store."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"stageStarBundle",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Clear StarBundle",
					"security":"0",
					"summary":"Removes all entries from [Type]Version.xml file and sets it back to empty Versions",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"BundleType",
								"type":"String",
								"_text":"Type of the bundle (Changeset or Managed)."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"clearStarBundle",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Bootstrap StarBundle",
					"security":"0",
					"summary":"Overrides the managed StarBundleDescriptor with an empty one that only has the baseDir property set",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"HeadendId",
								"type":"String",
								"_text":"Id of this headend."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"bootstrapStarBundle",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Bootstrap StarFlags",
					"security":"0",
					"summary":"Overrides the managed StarFlags file with one that has only the passed in flags",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"Flag",
								"type":"String",
								"_text":"Flag to put on this box."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"bootstrapStarFlags",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Reset All StarBundle Versions",
					"security":"0",
					"summary":"Reset the StarBundle Versions for all files in the specified catalog type.",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"BType",
								"type":"String",
								"_text":"StarBundle Type."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"resetAllStarBundleVersions",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Reset StarBundle Versions",
					"security":"0",
					"summary":"Resets specific entries from [Type]Version.xml as specified in the reset XML file",
					"category":"Cleanup",
					"param":[
						
							{
								"name":"File",
								"type":"String",
								"_text":"Reset file."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"resetStarBundleVersions",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Bundle Versions",
					"security":"2",
					"summary":"Returns info about Managed and ChangeSet StarBundle versions. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBundleVersions",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Fix Version Files",
					"security":"0",
					"summary":"Removes corrupted version files so that this client can continue receiving starbundles.",
					"category":"Status",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"fixVersionFileJob",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Change TimeZone and send notification",
					"security":"0",
					"summary":"Changes TimeZone and sends notification of TimeZone change. Restart the processes managed by the I2 Service.",
					"category":"",
					"param":[
						
							{
								"name":"TimeZoneString",
								"type":"String",
								"_text":"New TimeZone value"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"changeTimeZone",
								"queue":"StarBundle"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Update Image Sequences",
					"security":"0",
					"summary":"Remakes any image sequences needed.",
					"category":"",
					"param":[
						
							{
								"name":"ImageType",
								"type":"String",
								"_text":"Type of image sequence. For example: Radar.US, or Radar.PR (Optional)"				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"makeImageSequence",
								"queue":"RoutineImage"
							}
							
							 
					]
					}
					
					 
			]
			}
		