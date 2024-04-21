// // The javascript version of decode_sse_str!

// let snapshots = {};

// const decode_sse_str_js= function(sse_data_str, uuid){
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

