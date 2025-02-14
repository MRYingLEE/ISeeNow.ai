/***************************************************************************
 * Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
 * Copyright (c) 2016, QuantStack                                           *
 *                                                                          *
 * Distributed under the terms of the BSD 3-Clause License.                 *
 *                                                                          *
 * The full license is in the file LICENSE, distributed with this software. *
 ****************************************************************************/

 #include <string>
 #include <utility>
 #include <vector>
 
 #include "nlohmann/json.hpp"
 #include "xeus/xinterpreter2.hpp"
 
 namespace nl = nlohmann;
 
 namespace xeus
 {
     void xinterpreter2::execute_request2(xrequest_context context,
                                        send_reply_callback callback,
                                        nl::json content,
                                        nl::json metadata,
                                        execute_request_config config,
                                        nl::json user_expressions)
     {
         set_request_context(context);
         execute_request_impl2(callback,
                             m_execution_count,
                             std::move(content),
                             std::move(metadata),
                             config,
                             std::move(user_expressions));
     }
 }  // namespace xeus