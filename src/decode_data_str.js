// The javascript version of decode_data_str!

// let snapshots = {};

// const decode_data_str= function(sse_data_str){
//       const dataObj = JSON.parse(sse_data_str);
//       const latestData = dataObj.d;
//       const display_id = uuid+ dataObj.i;

//       let lastData = snapshots[display_id];

//       if (lastData) {
//         Object.keys(latestData).forEach((key) => {
//           if (!(key in lastData)) {
//             lastData[key] = latestData[key];
//           } else {
//             if (typeof latestData[key] === "object") {
//               if (latestData[key].delta) {
//                 lastData[key] += latestData[key].delta;
//               }
//             } else {
//               lastData[key] = latestData[key];
//             }
//           }
//           snapshots[display_id] = lastData;
//         });
//       } else {
//         snapshots[display_id] = latestData;
//       }

//       if (dataObj?.t === "u") {
//         update_data(
//           snapshots[display_id],
//           {},
//           { display_id:  display_id  }
//         );
//       } else {
//         display_data(
//           snapshots[display_id],
//           {},
//           { display_id:  display_id }
//         );
//       }
// }

// const process = async function (events) {
//   for await (let event of events) {
//     if (event.data) {
//       const sse_data_str=event.data;
//         // console.log(sse_data_str);
//       // decode_data_str(sse_data_str);  
//         decode_data_str_cpp(sse_data_str, global_uuid); 
//     }
//   }};

// await process(events);